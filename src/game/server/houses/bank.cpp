// made by fokkonaut

#include "bank.h"
#include <game/server/gamecontext.h>

CBank::CBank(CGameContext *pGameServer) : CHouse(pGameServer, HOUSE_BANK)
{
	for (int i = 0; i < MAX_CLIENTS; i++)
		m_aAssignmentMode[i] = ASSIGNMENT_NONE;
}

const char *CBank::GetWelcomeMessage(int ClientID)
{
	return Localizable("Welcome to the bank, %s! Press F4 to manage your bank account.");
}

const char *CBank::GetConfirmMessage(int ClientID)
{
	return Localizable("Are you sure?");
}

const char *CBank::GetEndMessage(int ClientID)
{
	if (m_aClients[ClientID].m_State == STATE_CHOSE_ASSIGNMENT)
		return Localizable("You can't use the bank without an account. Check '/account'.");
	return Localizable("You cancelled the assignment.");
}

bool CBank::NotLoggedIn(int ClientID)
{
	if (GameServer()->m_apPlayers[ClientID]->GetAccID() < ACC_START)
	{
		EndSession(ClientID, true);
		m_aAssignmentMode[ClientID] = ASSIGNMENT_NONE;
		return true;
	}
	return false;
}

void CBank::OnSuccess(int ClientID)
{
	// Deposits and withdrawals are disabled: all money is stored in the bank account directly
	if (NotLoggedIn(ClientID))
		return;
}

void CBank::SetAssignment(int ClientID, int Dir)
{
	if (NotLoggedIn(ClientID))
		return;
}

void CBank::OnPageChange(int ClientID)
{
	char aMsg[512];
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientID];
	m_aAssignmentMode[ClientID] = ASSIGNMENT_NONE;
	str_copy(aMsg, pPlayer->Localize("Welcome to the bank!\n\nThis feature is currently disabled and your money is instantly saved."), sizeof(aMsg));
	SendWindow(ClientID, aMsg);
	m_aClients[ClientID].m_LastMotd = Server()->Tick();
}

int CBank::GetAmount(int Type, int ClientID)
{
	if (Type == AMOUNT_EVERYTHING)
		return 0;

	switch (Type)
	{
	case AMOUNT_100: return 100;
	case AMOUNT_1K: return 1000;
	case AMOUNT_5K: return 5000;
	case AMOUNT_10K: return 10000;
	case AMOUNT_50K: return 50000;
	case AMOUNT_100K: return 100000;
	case AMOUNT_500K: return 500000;
	case AMOUNT_1MIL: return 1000000;
	case AMOUNT_5MIL: return 5000000;
	case AMOUNT_10MIL: return 10000000;
	case AMOUNT_50MIL: return 50000000;
	case AMOUNT_100MIL: return 100000000;
	default: return 0;
	}
}
