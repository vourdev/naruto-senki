#include "Online/Net/ReliableChannel.h"

#include <algorithm>

namespace online
{
namespace
{
// Reliable sequence numbers occupy 1..65535 (0 is reserved for unreliable/unset),
// forming a cycle of period kSeqMod = 65535.
constexpr int32_t kSeqMod = 65535;
constexpr int32_t kSeqHalf = 32767;

inline uint16_t seqNext(uint16_t s)
{
	return s >= kSeqMod ? 1 : uint16_t(s + 1);
}

// Signed modular delta (a - b) in [-32767..+32767] over the 1..65535 ring.
inline int32_t seqDiff(uint16_t a, uint16_t b)
{
	int32_t d = int32_t(a) - int32_t(b);
	if (d > kSeqHalf)
		d -= kSeqMod;
	else if (d < -kSeqHalf)
		d += kSeqMod;
	return d;
}
} // namespace

void ReliableChannel::queueReliable(MsgType type, std::vector<uint8_t> payload)
{
	if (_failed)
		return;
	if (_pending.size() >= kMaxPending)
	{
		_failed = true;
		_pending.clear();
		return;
	}
	_pending.push_back(Pending{_nextSeq, type, std::move(payload), -1.0, 0});
	_nextSeq = seqNext(_nextSeq);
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
		const uint16_t oldest = _pending.front().seq;
		for (auto &p : _pending)
		{
			const int32_t dist = seqDiff(p.seq, oldest);
			if (dist < 0 || dist >= int32_t(kWindow))
				break;
			// back off while the air is busy instead of bursting resends into it
			const double delay = kResendDelay * std::min(4, 1 + p.sends / 8);
			if (p.lastSent >= 0 && now - p.lastSent < delay)
				continue;
			if (p.firstSent < 0)
				p.firstSent = now;
			else if (now - p.firstSent > kGiveUpSec)
			{
				_failed = true;
				return;
			}
			ByteWriter w;
			writeHeader(header(p.type, Channel::Reliable, p.seq), w);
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
	auto isAcked = [ack, bits](uint16_t s) {
		if (s == ack)
			return true;
		const int32_t back = seqDiff(ack, s);
		if (back >= 1 && back <= 32)
			return (bits & (1u << uint32_t(back - 1))) != 0;
		return false;
	};
	_pending.erase(std::remove_if(_pending.begin(), _pending.end(),
								  [&](const Pending &p) { return isAcked(p.seq); }),
				   _pending.end());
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
	const int32_t diff = seqDiff(seq, _remoteAck);
	if (diff > 0)
	{
		const uint32_t shift = uint32_t(diff);
		_remoteBits = shift >= 32 ? 0 : (_remoteBits << shift);
		if (shift <= 32)
			_remoteBits |= 1u << (shift - 1); // previous newest acked
		_remoteAck = seq;
	}
	else if (diff < 0)
	{
		const uint32_t back = uint32_t(-diff);
		if (back >= 1 && back <= 32)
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
	if (h.seq == 0)
		return true;

	const int32_t ahead = seqDiff(h.seq, _expected);
	if (ahead < 0 || ahead >= 1024) // duplicate/old or absurdly far ahead
		return true;

	const uint64_t key = _expectedUnwrapped + uint64_t(ahead);
	_held.emplace(key, Delivered{type, std::move(payload)});
	for (auto it = _held.find(_expectedUnwrapped); it != _held.end(); it = _held.find(_expectedUnwrapped))
	{
		out.push_back(std::move(it->second));
		_held.erase(it);
		_expected = seqNext(_expected);
		++_expectedUnwrapped;
	}
	return true;
}
} // namespace online
