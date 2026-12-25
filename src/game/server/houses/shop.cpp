// made by fokkonaut

#include "shop.h"
#include <game/server/gamecontext.h>

static const char *ShopSupportURL(CGameContext *pGameServer, CPlayer *pPlayer)
{
	const char *pSupportURL = pGameServer->Config()->m_SvSupportURL;
	return pSupportURL[0] ? pSupportURL : pPlayer->Localize("None");
}

static void FormatShopDescription(CGameContext *pGameServer, CPlayer *pPlayer, const char *pDescription, char *pOut, int OutSize)
{
	const char *pLocalized = pPlayer->Localize(pDescription);
	if (str_find(pLocalized, "%s"))
		str_format(pOut, OutSize, pLocalized, ShopSupportURL(pGameServer, pPlayer));
	else
		str_copy(pOut, pLocalized, OutSize);
}

CShop::CShop(CGameContext *pGameServer, int Type) : CHouse(pGameServer, Type)
{
	// shop types only
	if (Type != HOUSE_SHOP)
		return;

	m_aItems[PAGE_MAIN].m_Used = true;
	for (int i = PAGE_MAIN+1; i < MAX_PLOTS; i++)
		m_aItems[i].m_Used = false;

	m_NumItems = NUM_ITEMS_SHOP;
	m_NumItemsList = NUM_ITEMS_SHOP_LIST;

	AddItem("Shotgun", 2, 300, TIME_DEATH, "");
	AddItem("Grenade", 3, 500, TIME_DEATH, "");
	AddItem("Laser", 5, 750, TIME_DEATH, "");
	AddItem("Rainbow", 10, 5000, TIME_DISCONNECT, Localizable("Rainbow will make your tee change the color very fast."));
	AddItem("Spooky Ghost", 15, 10000, TIME_DISCONNECT, Localizable("Using this item you can hide from other players behind bushes. If your ghost is activated you will be able to shoot plasma projectiles."));
	AddItem("Ninjajetpack", 30, 100000, TIME_FOREVER, Localizable("It will make your jetpack gun be a ninja. Toggle it using '/ninjajetpack'."));
	AddItem("Taser", 65, -1, TIME_FOREVER, Localizable("Taser is a rifle that freezes a player. For more information about the taser and your taser stats, please visit '/taser'."));
	AddItem("Projectile Hammer", 20, 25000, TIME_DISCONNECT, Localizable("Using this item you can redirect projectiles by hitting them with your hammer."));
	AddItem("Premium", 1, 150, TIME_30_DAYS, Localizable("Premium gives you some benefits, check '/premium'.\n\nRUB top-up via support: %s"), 1, CURRENCY_RUBLES);
	AddItem("Ultra", 1, 0, TIME_FOREVER, Localizable("Soon..."), 1, CURRENCY_MONEY, false);

	static char aaBuf2[NUM_TASER_LEVELS][32];
	for (int i = 0; i < NUM_TASER_LEVELS; i++)
	{
		str_format(aaBuf2[i], sizeof(aaBuf2[i]), "Taser Level %d", i+1);
		AddItem(aaBuf2[i], m_aItems[ITEM_TASER].m_Level, GameServer()->m_Accounts.m_aTaserPrice[i], m_aItems[ITEM_TASER].m_Time, m_aItems[ITEM_TASER].m_pDescription);
	}
}

void CShop::AnnounceUnlockedItems(CPlayer *pPlayer, int OldLevel, int NewLevel)
{
	if (!pPlayer || NewLevel <= OldLevel)
		return;

	char aItems[512] = "";
	for (int i = PAGE_MAIN + 1; i < m_NumItemsList; i++)
	{
		if (!m_aItems[i].m_Used || !m_aItems[i].m_Available)
			continue;
		if (m_aItems[i].m_Level <= OldLevel || m_aItems[i].m_Level > NewLevel)
			continue;
		if (aItems[0] != '\0')
			str_append(aItems, ", ", sizeof(aItems));
		str_append(aItems, m_aItems[i].m_pName, sizeof(aItems));
	}

	if (aItems[0] == '\0')
		return;

	char aBuf[768];
	str_format(aBuf, sizeof(aBuf), pPlayer->Localize("Unlocked in the shop: %s"), aItems);
	GameServer()->SendChatTarget(pPlayer->GetCID(), aBuf);
}

void CShop::AddItem(const char *pName, int Level, float Price, int Time, const char *pDescription, int Amount, int Currency, bool Available)
{
	for (int i = 0; i < m_NumItems; i++)
	{
		if (!m_aItems[i].m_Used)
		{
			m_aItems[i].m_pName = pName;
			m_aItems[i].m_Level = Level;
			m_aItems[i].m_Price = Price;
			m_aItems[i].m_Time = Time;
			m_aItems[i].m_pDescription = pDescription;
			m_aItems[i].m_Amount = Amount;
			m_aItems[i].m_Currency = Currency;
			m_aItems[i].m_Available = Available;
			m_aItems[i].m_Used = true;
			break;
		}
	}
}

bool CShop::PageValid(int Page)
{
	return true;
}

const char *CShop::GetWelcomeMessage(int ClientID)
{
	return Localizable("Welcome to the shop, %s! Press F4 to start shopping.");
}

const char *CShop::GetConfirmMessage(int ClientID)
{
	return Localizable("Are you sure you want to buy this item?");
}

const char *CShop::GetEndMessage(int ClientID)
{
	return Localizable("You canceled the purchase.");
}

const char *CShop::GetHeadline(int Item)
{
	if (Item <= 0 || Item >= m_NumItems)
		return "Unknown";

	static char aRet[64];
	mem_zero(aRet, sizeof(aRet));

	int s = 0;

	int NameLength = str_length(m_aItems[Item].m_pName) + 1;
	for (int i = 0; i < NameLength; i++)
	{
		aRet[s] = str_uppercase(m_aItems[Item].m_pName[i]);
		if (i == NameLength - 2)
			break;
		str_append(aRet, " ", sizeof(aRet));
		s += 2;
	}

	return aRet;
}

const char *CShop::GetTimeMessage(int Time)
{
	switch (Time)
	{
	case TIME_DEATH: return Localizable("You own this item until you die.");
	case TIME_DISCONNECT: return Localizable("You own this item until\nyou disconnect.");
	case TIME_FOREVER: return Localizable("You own this item forever.");
	case TIME_30_DAYS: return Localizable("You own this item for 30 days.");
	case TIME_20_DAYS: return Localizable("You own this item for 20 days.");
	case TIME_7_DAYS: return Localizable("You own this item for 7 days.");
	case TIME_5_DAYS: return Localizable("You own this item for 5 days.");
	}
	return "Unknown";
}

void CShop::OnSuccess(int ClientID)
{
	BuyItem(ClientID, m_aClients[ClientID].m_Page);
}

void CShop::OnPageChange(int ClientID)
{
	m_aBackgroundItem[ClientID] = m_aClients[ClientID].m_Page;

	if (IsType(HOUSE_SHOP))
	{
		if (m_aClients[ClientID].m_Page == ITEM_TASER)
		{
			CAccounts::AccountInfo *pAccount = &GameServer()->m_Accounts.Get(GameServer()->m_apPlayers[ClientID]->GetAccID());
			m_aBackgroundItem[ClientID] = clamp(TASER_LEVEL_1 + pAccount->m_TaserLevel, (int)TASER_LEVEL_1, (int)TASER_LEVEL_10);
		}
	}

	// send page
	int Item = m_aBackgroundItem[ClientID];
	int Page = m_aClients[ClientID].m_Page;
	char aMsg[1024];
	if (m_aClients[ClientID].m_Page <= PAGE_MAIN)
	{
		str_copy(aMsg, GameServer()->m_apPlayers[ClientID]->Localize("Welcome to the shop!\n\nBy shooting to the right you go one site forward, and by shooting left you go one site back."), sizeof(aMsg));
	}
	else if (!m_aItems[Item].m_Available)
	{
		char aDescription[512];
		FormatShopDescription(GameServer(), GameServer()->m_apPlayers[ClientID], m_aItems[Item].m_pDescription, aDescription, sizeof(aDescription));
		str_format(aMsg, sizeof(aMsg), "%s\n\n%s", GetHeadline(Item), aDescription);
		SendWindow(ClientID, aMsg, GameServer()->m_apPlayers[ClientID]->Localize("This item is currently not available."), Page);
		m_aClients[ClientID].m_LastMotd = Server()->Tick();
		return;
	}
	else
	{
		char aDescription[512];
		FormatShopDescription(GameServer(), GameServer()->m_apPlayers[ClientID], m_aItems[Item].m_pDescription, aDescription, sizeof(aDescription));

		char aAmount[64] = "\n";
		if (m_aItems[Item].m_Amount > 1)
			str_format(aAmount, sizeof(aAmount), "Amount: %d\n\n", m_aItems[Item].m_Amount);

		char aPrice[32];
		if (m_aItems[Item].m_Currency == CURRENCY_RUBLES)
			str_format(aPrice, sizeof(aPrice), "%d RUB", (int)m_aItems[Item].m_Price);
		else
			str_format(aPrice, sizeof(aPrice), "%d", (int)m_aItems[Item].m_Price);

		str_format(aMsg, sizeof(aMsg),
			"%s\n\n"
			"Level: %d\n"
			"Price: %s\n"
			"Time: %s\n"
			"%s"
			"%s",
			GetHeadline(Item),
			m_aItems[Item].m_Level,
			aPrice,
			GameServer()->m_apPlayers[ClientID]->Localize(GetTimeMessage(m_aItems[Item].m_Time)),
			aAmount,
			aDescription
		);
	}

	SendWindow(ClientID, aMsg, GameServer()->m_apPlayers[ClientID]->Localize("If you want to buy an item, press F3"), Page);
	m_aClients[ClientID].m_LastMotd = Server()->Tick();
}

void CShop::BuyItem(int ClientID, int Item)
{
	CPlayer *pPlayer = GameServer()->m_apPlayers[ClientID];
	if (pPlayer->GetAccID() < ACC_START)
	{
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You must be logged in to use the shop."));
		return;
	}
	if (Item <= PAGE_MAIN || Item >= m_NumItemsList)
	{
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("Invalid item"));
		return;
	}

	CCharacter *pChr = GameServer()->GetPlayerChar(ClientID);
	if (!pChr)
		return;
	if (!m_aItems[Item].m_Available)
	{
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("This item is currently not available."));
		return;
	}
	if (pPlayer->m_SpookyGhost && (Item == ITEM_SHOTGUN || Item == ITEM_GRENADE || Item == ITEM_LASER))
	{
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You can't buy weapons while Spooky Ghost is active"));
		return;
	}
	CAccounts::AccountInfo *pAccount = &GameServer()->m_Accounts.Get(pPlayer->GetAccID());

	char aMsg[128];
	int ItemID = Item;
	int Amount = m_aItems[Item].m_Amount;

	char aDescription[64];
	str_copy(aDescription, m_aItems[ItemID].m_pName, sizeof(aDescription));

	if (IsType(HOUSE_SHOP))
	{
		if (Item == ITEM_TASER)
			ItemID = m_aBackgroundItem[ClientID];

		// Check whether we have the item already
		if ((Item == ITEM_SHOTGUN				&& pChr->GetWeaponGot(WEAPON_SHOTGUN))
			|| (Item == ITEM_GRENADE			&& pChr->GetWeaponGot(WEAPON_GRENADE))
			|| (Item == ITEM_LASER				&& pChr->GetWeaponGot(WEAPON_LASER))
			|| (Item == ITEM_RAINBOW				&& (pChr->m_Rainbow || pPlayer->m_InfRainbow))
			|| (Item == ITEM_SPOOKY_GHOST		&& pAccount->m_SpookyGhost)
			//|| (Item == ITEM_VIP				&& pAccount->m_VIP) // vip can be bought unlimited times
			|| (Item == ITEM_NINJAJETPACK		&& pAccount->m_Ninjajetpack)
			|| (Item == ITEM_TASER				&& pAccount->m_TaserLevel >= NUM_TASER_LEVELS)
			|| (Item == ITEM_PROJECTILE_HAMMER  && (pPlayer->m_HasProjectileHammer && pChr->m_ProjectileHammer))
			)
		{
			bool UseThe = false;

			switch (Item)
			{
			case ITEM_TASER:															GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You already have the maximum taser level")); break;
			case ITEM_SPOOKY_GHOST:									UseThe = true;
				// fallthrough
			default:
				if (UseThe)
					str_format(aMsg, sizeof(aMsg), pPlayer->Localize("You already have the %s"), m_aItems[ItemID].m_pName);
				else
					str_format(aMsg, sizeof(aMsg), pPlayer->Localize("You already have %s"), m_aItems[ItemID].m_pName);
				GameServer()->SendChatTarget(ClientID, aMsg);
			}
			return;
		}

		if (pAccount->m_VIP && ((Item == ITEM_VIP && pAccount->m_VIP != VIP_CLASSIC) || (Item == ITEM_VIP_PLUS && pAccount->m_VIP != VIP_PLUS)))
		{
			GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You can not buy this VIP level while owning another one"));
			return;
		}
	}
	if (Amount <= 0)
		return;

	float Price = Amount * (m_aItems[ItemID].m_Price/m_aItems[ItemID].m_Amount);
	int64 RublePrice = (int64)Price;

	// check for the correct price
	if (m_aItems[ItemID].m_Currency == CURRENCY_RUBLES)
	{
		if (pAccount->m_Rubles < RublePrice)
		{
			GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You don't have enough rubles"));
			return;
		}
	}
	else if (pPlayer->GetUsableMoney() < Price)
	{
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("You don't have enough money"));
		return;
	}

	// check for the correct level
	if (pAccount->m_Level < m_aItems[ItemID].m_Level)
	{
		str_format(aMsg, sizeof(aMsg), pPlayer->Localize("Your level is too low, you need to be level %d to buy %s"), m_aItems[ItemID].m_Level, m_aItems[ItemID].m_pName);
		GameServer()->SendChatTarget(ClientID, aMsg);
		return;
	}

	// send a message that we bought the item
	str_format(aMsg, sizeof(aMsg), pPlayer->Localize("You bought %s %s"), aDescription, m_aItems[ItemID].m_Time == TIME_DEATH ? pPlayer->Localize("until death") : m_aItems[ItemID].m_Time == TIME_DISCONNECT ? pPlayer->Localize("until disconnect") : "");
	GameServer()->SendChatTarget(ClientID, aMsg);
	if (Item == ITEM_VIP)
		GameServer()->SendChatTarget(ClientID, pPlayer->Localize("Check '/account' for more information about the expiration date"));

	// apply payment
	if (m_aItems[ItemID].m_Currency == CURRENCY_RUBLES)
	{
		pAccount->m_Rubles -= RublePrice;
	}
	else
	{
		str_format(aMsg, sizeof(aMsg), "money, bought '%s'", aDescription);
		pPlayer->BankTransaction(-Price, aMsg);
	}

	// give us the bought item
	switch (Item)
	{
	case ITEM_SHOTGUN:			pChr->GiveWeapon(WEAPON_SHOTGUN); break;
	case ITEM_GRENADE:			pChr->GiveWeapon(WEAPON_GRENADE); break;
	case ITEM_LASER:			pChr->GiveWeapon(WEAPON_LASER); break;
	case ITEM_RAINBOW:			pChr->Rainbow(true, -1, true); break;
	case ITEM_SPOOKY_GHOST:		pAccount->m_SpookyGhost = true; break;
	case ITEM_VIP:				pAccount->m_VIP = VIP_CLASSIC; pPlayer->SetExpireDate(Item); break;
	case ITEM_NINJAJETPACK:		pAccount->m_Ninjajetpack = true; break;
	case ITEM_TASER:			pAccount->m_TaserLevel++; break;
	case ITEM_PROJECTILE_HAMMER:pPlayer->m_HasProjectileHammer = true; pChr->ProjectileHammer(true, -1, true); break;
	}

	GameServer()->OnShopPurchase((int64)Price, m_aItems[ItemID].m_Currency);
}
