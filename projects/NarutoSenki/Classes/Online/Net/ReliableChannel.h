// Per-peer channel over UDP: reliable-ordered messages (ack + resend) and unreliable
// messages that piggyback the latest acks. One message per packet.
#pragma once
#include "Online/Proto/Messages.h"

#include <cstdint>
#include <deque>
#include <map>
#include <vector>

namespace online
{
struct Delivered
{
	MsgType type;
	std::vector<uint8_t> payload;
};

class ReliableChannel
{
public:
	static constexpr double kResendDelay = 0.1; // seconds, grows to 4x while a message stays unacked
	static constexpr double kGiveUpSec = 15.0;	// unacked this long = peer unreachable
	static constexpr uint16_t kWindow = 32;
	// Unacked reliable messages a peer may owe us. A peer that falls this far behind cannot
	// catch up (ordering forbids dropping), so the channel is marked failed instead of growing.
	static constexpr size_t kMaxPending = 512;

	void queueReliable(MsgType type, std::vector<uint8_t> payload);
	// new reliable sends, due resends and, if the peer is owed an ack, one ack-only packet
	void buildOutgoing(double now, std::vector<std::vector<uint8_t>> &packets);
	std::vector<uint8_t> wrapUnreliable(MsgType type, const std::vector<uint8_t> &payload);
	// processes acks; appends in-order reliable messages and the unreliable message, if any
	bool onReceive(const PacketHeader &h, ByteReader &body, std::vector<Delivered> &out);

	bool failed() const { return _failed; }
	size_t pendingCount() const { return _pending.size(); }

	// Advances sequence counters to `seq` (1..65535); used by wrap-around unit tests.
	void seedSeqForTest(uint16_t nextSend, uint16_t expectedRecv)
	{
		_nextSeq = nextSend == 0 ? 1 : nextSend;
		_expected = expectedRecv == 0 ? 1 : expectedRecv;
	}

private:
	struct Pending
	{
		uint16_t seq = 0;
		MsgType type;
		std::vector<uint8_t> payload;
		double lastSent = -1;
		int sends = 0;
		double firstSent = -1; // keep last: Pending is aggregate-initialised
	};

	PacketHeader header(MsgType type, Channel ch, uint16_t seq) const;
	void noteReceived(uint16_t seq);
	void applyAcks(uint16_t ack, uint32_t bits);

	uint16_t _nextSeq = 1;
	std::deque<Pending> _pending; // FIFO send order (wrap-safe across 65535 -> 1)

	bool _haveRemote = false;
	uint16_t _remoteAck = 0;
	uint32_t _remoteBits = 0;
	bool _ackOwed = false;

	uint16_t _expected = 1;
	uint64_t _expectedUnwrapped = 1;
	std::map<uint64_t, Delivered> _held; // out-of-order reliable messages by unwrapped seq

	bool _failed = false;
};
} // namespace online
