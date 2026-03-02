#pragma once
#include "..\..\Common\Network\NetworkPlayerInterface.h"

// Windows stub for Xbox-specific network player.
// Wraps an IQNetPlayer and implements the INetworkPlayer interface.
class NetworkPlayerXbox : public INetworkPlayer
{
public:
	NetworkPlayerXbox(IQNetPlayer *pQNetPlayer) : m_pQNetPlayer(pQNetPlayer), m_pSocket(NULL) {}

	IQNetPlayer *GetQNetPlayer() { return m_pQNetPlayer; }

	virtual unsigned char GetSmallId() override { return m_pQNetPlayer->GetSmallId(); }
	virtual void SendData(INetworkPlayer *player, const void *pvData, int dataSize, bool lowPriority) override
	{
		NetworkPlayerXbox *pTarget = static_cast<NetworkPlayerXbox*>(player);
		DWORD flags = lowPriority ? 0 : (QNET_SENDDATA_RELIABLE | QNET_SENDDATA_SEQUENTIAL);
		m_pQNetPlayer->SendData(pTarget->m_pQNetPlayer, pvData, (DWORD)dataSize, flags);
	}
	virtual bool IsSameSystem(INetworkPlayer *player) override
	{
		NetworkPlayerXbox *pOther = static_cast<NetworkPlayerXbox*>(player);
		return m_pQNetPlayer->IsSameSystem(pOther->m_pQNetPlayer);
	}
	virtual int GetSendQueueSizeBytes(INetworkPlayer *player, bool lowPriority) override
	{
		NetworkPlayerXbox *pOther = player ? static_cast<NetworkPlayerXbox*>(player) : NULL;
		return (int)m_pQNetPlayer->GetSendQueueSize(pOther ? pOther->m_pQNetPlayer : NULL, QNET_GETSENDQUEUESIZE_BYTES);
	}
	virtual int GetSendQueueSizeMessages(INetworkPlayer *player, bool lowPriority) override
	{
		NetworkPlayerXbox *pOther = player ? static_cast<NetworkPlayerXbox*>(player) : NULL;
		return (int)m_pQNetPlayer->GetSendQueueSize(pOther ? pOther->m_pQNetPlayer : NULL, QNET_GETSENDQUEUESIZE_MESSAGES);
	}
	virtual int GetCurrentRtt() override { return (int)m_pQNetPlayer->GetCurrentRtt(); }
	virtual bool IsHost() override { return m_pQNetPlayer->IsHost(); }
	virtual bool IsGuest() override { return m_pQNetPlayer->IsGuest(); }
	virtual bool IsLocal() override { return m_pQNetPlayer->IsLocal(); }
	virtual int GetSessionIndex() override { return m_pQNetPlayer->GetSessionIndex(); }
	virtual bool IsTalking() override { return m_pQNetPlayer->IsTalking(); }
	virtual bool IsMutedByLocalUser(int userIndex) override { return m_pQNetPlayer->IsMutedByLocalUser((DWORD)userIndex); }
	virtual bool HasVoice() override { return m_pQNetPlayer->HasVoice(); }
	virtual bool HasCamera() override { return m_pQNetPlayer->HasCamera(); }
	virtual int GetUserIndex() override { return m_pQNetPlayer->GetUserIndex(); }
	virtual void SetSocket(Socket *pSocket) override { m_pSocket = pSocket; }
	virtual Socket *GetSocket() override { return m_pSocket; }
	virtual const wchar_t *GetOnlineName() override { return m_pQNetPlayer->GetGamertag(); }
	virtual wstring GetDisplayName() override { return wstring(m_pQNetPlayer->GetGamertag()); }
	virtual PlayerUID GetUID() override { return m_pQNetPlayer->GetXuid(); }

private:
	IQNetPlayer *m_pQNetPlayer;
	Socket      *m_pSocket;
};
