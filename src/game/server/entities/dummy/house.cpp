// made by fokkonaut

#include "house.h"
#include <game/server/gamecontext.h>

#include "macros.h"

CDummyHouse::CDummyHouse(CCharacter *pChr, int Mode)
: CDummyBase(pChr, Mode)
{
	if (Mode == DUMMYMODE_TAVERN_DUMMY)
	{
		m_pCharacter->Passive(true, -1, true);
	}
	else if (Mode == DUMMYMODE_SHOP_DUMMY)
	{
		GameServer()->ApplyShopDummyAimAtSpawn(m_pCharacter);
	}
}

void CDummyHouse::OnTick()
{
	int Type;
	switch (Mode())
	{
	case DUMMYMODE_SHOP_DUMMY: Type = HOUSE_SHOP; break;
	case DUMMYMODE_PLOT_SHOP_DUMMY: Type = HOUSE_PLOT_SHOP; break;
	case DUMMYMODE_BANK_DUMMY: Type = HOUSE_BANK; break;
	case DUMMYMODE_TAVERN_DUMMY: Type = HOUSE_TAVERN; break;
	default: return;
	}

	// Force the configured weapon for the shop bot, it spawns with the gun by default
	if (Mode() == DUMMYMODE_SHOP_DUMMY)
	{
		const int Weapon = GameServer()->Config()->m_SvShopDummyWeapon;
		if (Weapon >= 0 && Weapon < NUM_WEAPONS &&
			m_pCharacter->GetActiveWeaponUnclamped() != Weapon)
		{
			if (!m_pCharacter->GetWeaponGot(Weapon))
				m_pCharacter->GiveWeapon(Weapon);

			m_WantedWeapon = Weapon;
		}
	}

	CCharacter *pChr = GameWorld()->ClosestCharacterMode(GetPos(), m_pCharacter, m_pPlayer->GetCID(), 9);
	if (pChr && GameServer()->m_pHouses[Type]->IsInside(pChr->GetPlayer()->GetCID()))
	{
		AimPos(pChr->GetPos());
	}

	if (!GameServer()->m_pHouses[Type]->IsInside(m_pPlayer->GetCID()) && m_pPlayer->m_ForceSpawnPos == vec2(-1, -1) && TicksPassed(400))
	{
		Die();
		return;
	}
}