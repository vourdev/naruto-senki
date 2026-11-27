// Per-peer channel over UDP: reliable-ordered messages (ack + resend) and unreliable
// messages that piggyback the latest acks. One message per packet.
#pragma once
#include "Online/Proto/Messages.h"

#include <cstdint>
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
	static constexpr double kResendDelay = 0.1; // seconds
	static constexpr int kMaxSends = 50;
	static constexpr uint16_t kWindow = 32;

	void queueReliable(MsgType type, std::vector<uint8_t> payload);
	// new reliable sends, due resends and, if the peer is owed an ack, one ack-only packet
	void buildOutgoing(double now, std::vector<std::vector<uint8_t>> &packets);
	std::vector<uint8_t> wrapUnreliable(MsgType type, const std::vector<uint8_t> &payload);
	// processes acks; appends in-order reliable messages and the unreliable message, if any
	bool onReceive(const PacketHeader &h, ByteReader &body, std::vector<Delivered> &out);

	bool failed() const { return _failed; }
	size_t pendingCount() const { return _pending.size(); }

private:
	struct Pending
	{
		MsgType type;
		std::vector<uint8_t> payload;
		double lastSent = -1;
		int sends = 0;
	};

	PacketHeader header(MsgType type, Channel ch, uint16_t seq) const;
	void noteReceived(uint16_t seq);
	void applyAcks(uint16_t ack, uint32_t bits);

	uint16_t _nextSeq = 1;
	std::map<uint16_t, Pending> _pending; // by seq (wrap handled by the window)

	bool _haveRemote = false;
	uint16_t _remoteAck = 0;
	uint32_t _remoteBits = 0;
	bool _ackOwed = false;

	uint16_t _expected = 1;
	std::map<uint16_t, Delivered> _held; // out-of-order reliable messages

	bool _failed = false;
};
} // namespace online
