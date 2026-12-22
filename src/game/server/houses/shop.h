// made by fokkonaut

#ifndef GAME_HOUSES_SHOP_H
#define GAME_HOUSES_SHOP_H

#include "house.h"
#include <engine/shared/protocol.h>
#include <game/mapitems.h>

class CPlayer;

enum ShopItems
{
	ITEM_SHOTGUN = PAGE_MAIN+1,
	ITEM_GRENADE,
	ITEM_LASER,
	ITEM_RAINBOW,
	ITEM_SPOOKY_GHOST,
	ITEM_NINJAJETPACK,
	ITEM_TASER,
	ITEM_PROJECTILE_HAMMER,
	ITEM_PREMIUM,
	ITEM_ULTRA,
	NUM_ITEMS_SHOP_LIST,

	TASER_LEVEL_1,
	TASER_LEVEL_2,
	TASER_LEVEL_3,
	TASER_LEVEL_4,
	TASER_LEVEL_5,
	TASER_LEVEL_6,
	TASER_LEVEL_7,
	TASER_LEVEL_8,
	TASER_LEVEL_9,
	TASER_LEVEL_10,
	NUM_ITEMS_SHOP,

	// aliases kept for existing account/expiration code
	ITEM_VIP = ITEM_PREMIUM,
	ITEM_VIP_PLUS = ITEM_ULTRA,
};

enum ShopCurrency
{
	CURRENCY_MONEY,
	CURRENCY_RUBLES,
};

enum ShopTime
{
	TIME_DEATH,
	TIME_DISCONNECT,
	TIME_FOREVER,
	TIME_30_DAYS,
	TIME_20_DAYS,
	TIME_7_DAYS,
	TIME_5_DAYS,
};

enum ShopExpire
{
	// days until item expired
	ITEM_EXPIRE_VIP = 30,
	ITEM_EXPIRE_VIP_PLUS = 20,
};

class CShop : public CHouse
{
private:
	struct ItemInfo
	{
		bool m_Used;
		const char *m_pName;
		int m_Level;
		float m_Price;
		int m_Time;
		const char *m_pDescription;
		int m_Amount;
		int m_Currency;
		bool m_Available;
	} m_aItems[MAX_PLOTS];
	
	void AddItem(const char *pName, int Level, float Price, int Time, const char *pDescription, int Amount = 1, int Currency = CURRENCY_MONEY, bool Available = true);
	void BuyItem(int ClientID, int Item);
	
	const char *GetHeadline(int Item);
	const char *GetTimeMessage(int Time);

	virtual int NumPages() { return m_NumItemsList; }
	virtual bool PageValid(int Page);
	int m_aBackgroundItem[MAX_CLIENTS];

	int m_NumItems;
	int m_NumItemsList;

public:
	CShop(CGameContext *pGameServer, int Type);
	virtual ~CShop() {};

	const char *GetItemName(int Item) { return m_aItems[Item].m_pName; }
	void AnnounceUnlockedItems(CPlayer *pPlayer, int OldLevel, int NewLevel);

	virtual void OnPageChange(int ClientID);
	virtual void OnSuccess(int ClientID);
	virtual const char *GetWelcomeMessage(int ClientID);
	virtual const char *GetConfirmMessage(int ClientID);
	virtual const char *GetEndMessage(int ClientID);
};

#endif // GAME_HOUSES_SHOP_H
