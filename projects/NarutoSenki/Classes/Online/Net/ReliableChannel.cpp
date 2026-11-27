#include "Online/Net/ReliableChannel.h"

namespace online
{
namespace
{
// true when a is newer than b (16-bit wrap-around)
inline bool newer(uint16_t a, uint16_t b) { return int16_t(uint16_t(a - b)) > 0; }
} // namespace

void ReliableChannel::queueReliable(MsgType type, std::vector<uint8_t> payload)
{
	_pending[_nextSeq] = Pending{type, std::move(payload)};
	++_nextSeq;
	if (_nextSeq == 0)
		_nextSeq = 1;
}

PacketHeader ReliableChannel::header(MsgType type, Channel ch, uint16_t seq) const
{
	PacketHeader h;
	h.type = uint8_t(type);
	h.channel = uint8_t(ch);
	h.seq = seq;
	h.ack = _remoteAck;
	h.ackBits = _remoteBits;
	return h;
}

void ReliableChannel::buildOutgoing(double now, std::vector<std::vector<uint8_t>> &packets)
{
	if (_failed)
		return;
	bool sentSomething = false;
	if (!_pending.empty())
	{
		const uint16_t oldest = _pending.begin()->first;
		for (auto &kv : _pending)
		{
			if (uint16_t(kv.first - oldest) >= kWindow)
				break;
			Pending &p = kv.second;
			if (p.lastSent >= 0 && now - p.lastSent < kResendDelay)
				continue;
			if (p.sends >= kMaxSends)
			{
				_failed = true;
				return;
			}
			ByteWriter w;
			writeHeader(header(p.type, Channel::Reliable, kv.first), w);
			w.bytes(p.payload.data(), p.payload.size());
			packets.push_back(std::move(w.data()));
			p.lastSent = now;
			++p.sends;
			sentSomething = true;
		}
	}
	if (_ackOwed && !sentSomething)
		packets.push_back(wrapUnreliable(MsgType::Heartbeat, {}));
	_ackOwed = false;
}

std::vector<uint8_t> ReliableChannel::wrapUnreliable(MsgType type, const std::vector<uint8_t> &payload)
{
	ByteWriter w;
	writeHeader(header(type, Channel::Unreliable, 0), w);
	w.bytes(payload.data(), payload.size());
	_ackOwed = false;
	return w.data();
}

void ReliableChannel::applyAcks(uint16_t ack, uint32_t bits)
{
	if (ack == 0)
		return;
	_pending.erase(ack);
	for (uint16_t i = 0; i < 32; ++i)
		if (bits & (1u << i))
			_pending.erase(uint16_t(ack - 1 - i));
}

void ReliableChannel::noteReceived(uint16_t seq)
{
	if (!_haveRemote)
	{
		_haveRemote = true;
		_remoteAck = seq;
		_remoteBits = 0;
		return;
	}
	if (newer(seq, _remoteAck))
	{
		const uint16_t shift = uint16_t(seq - _remoteAck);
		_remoteBits = shift >= 32 ? 0 : (_remoteBits << shift);
		if (shift <= 32)
			_remoteBits |= 1u << (shift - 1); // the previous newest
		_remoteAck = seq;
	}
	else if (seq != _remoteAck)
	{
		const uint16_t back = uint16_t(_remoteAck - seq);
		if (back <= 32)
			_remoteBits |= 1u << (back - 1);
	}
}

bool ReliableChannel::onReceive(const PacketHeader &h, ByteReader &body, std::vector<Delivered> &out)
{
	applyAcks(h.ack, h.ackBits);
	std::vector<uint8_t> payload(body.cursor(), body.cursor() + body.remaining());
	const MsgType type = MsgType(h.type);

	if (h.channel != uint8_t(Channel::Reliable))
	{
		out.push_back({type, std::move(payload)});
		return true;
	}

	noteReceived(h.seq);
	_ackOwed = true;
	if (h.seq == 0 || !newer(uint16_t(h.seq + 1), _expected)) // older than expected: duplicate
		return true;
	if (uint16_t(h.seq - _expected) >= 1024)
		return true; // absurdly far ahead: ignore
	_held.emplace(h.seq, Delivered{type, std::move(payload)});
	for (auto it = _held.find(_expected); it != _held.end(); it = _held.find(_expected))
	{
		out.push_back(std::move(it->second));
		_held.erase(it);
		++_expected;
		if (_expected == 0)
			_expected = 1;
	}
	return true;
}
} // namespace online
