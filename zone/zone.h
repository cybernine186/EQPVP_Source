/*	EQEMu: Everquest Server Emulator
	Copyright (C) 2001-2002 EQEMu Development Team (http://eqemu.org)

	This program is free software; you can redistribute it and/or modify
	it under the terms of the GNU General Public License as published by
	the Free Software Foundation; version 2 of the License.

	This program is distributed in the hope that it will be useful,
	but WITHOUT ANY WARRANTY except by those people which sell it, which
	are required to give you total support for your newly bought product;
	without even the implied warranty of MERCHANTABILITY or FITNESS FOR
	A PARTICULAR PURPOSE. See the GNU General Public License for more details.

	You should have received a copy of the GNU General Public License
	along with this program; if not, write to the Free Software
	Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA 02111-1307 USA
*/
#ifndef ZONE_H
#define ZONE_H

#include "../common/eqtime.h"
#include "../common/linked_list.h"
#include "../common/rulesys.h"
#include "../common/types.h"
#include "../common/random.h"
#include "../common/string_util.h"
#include "zone_store.h"
#include "qglobals.h"
#include "spawn2.h"
#include "spawngroup.h"
#include "aa_ability.h"
#include "pathfinder_interface.h"
#include "global_loot_manager.h"

struct ZonePoint {
	float  x;
	float  y;
	float  z;
	float  heading;
	uint16 number;
	float  target_x;
	float  target_y;
	float  target_z;
	float  target_heading;
	uint16 target_zone_id;
	int32  target_zone_instance;
	uint32 client_version_mask;
};

struct ZoneClientAuth_Struct {
	uint32 ip;            // client's IP address
	uint32 wid;        // client's WorldID#
	uint32 accid;
	int16  admin;
	uint32 charid;
	uint32 lsid;
	bool   tellsoff;
	char   charname[64];
	char   lskey[30];
	bool   stale;
};

struct ZoneEXPModInfo {
	float ExpMod;
	float AAExpMod;
};

struct item_tick_struct {
	uint32      itemid;
	uint32      chance;
	uint32      level;
	int16       bagslot;
	std::string qglobal;
};

class Client;
class Expedition;
class Map;
class Mob;
class WaterMap;
extern EntityList entity_list;
struct NPCType;
struct ServerZoneIncomingClient_Struct;
class MobMovementManager;

class EventSystem
{
public:
	EventSystem();
	~EventSystem();
	bool IsRunning() { return m_running; }
	bool DisablePVP() { return m_disablepvp; }
	void Start();
	void Reset();
	
	void Process();
	
	void MessageAll(int color, std::string msg);
private:
	bool m_running;
	int m_phase;
	Timer m_timer;
	Timer m_timertwo;
	int m_counter;
	int m_countertwo;
	bool m_disablepvp;
};

class PlugEntry
{
public:
	PlugEntry(std::string name);
	~PlugEntry();
	
	std::string GetName() { return m_name; }
	bool Check();
private:
	Timer* m_timer;
	std::string m_name;
};

enum MatchState { MATCH_NONE = 0, MATCH_INITIALIZED = 1, MATCH_BUFFING = 2, MATCH_BUFFING_COUNTDOWN = 3, MATCH_RUNNING_COUNTDOWN = 4, MATCH_RUNNING = 5};
enum MatchPlayerState { PLAYER_INACTIVE = 0, PLAYER_DEAD = 1, PLAYER_ALIVE = 2 };
enum MatchTeamState { TEAM_INACTIVE = 0, TEAM_DEAD = 1, TEAM_ALIVE = 2 };

class MatchPlayer
{
public:
	MatchPlayer();
	MatchPlayer(std::string name);
	~MatchPlayer();
	
	void SetName(std::string name) { m_name = name; }
	std::string GetName() { return m_name; }
	
	void SetStatus(MatchPlayerState status) { m_status = status; }
	MatchPlayerState GetStatus() { return m_status; }
	
	bool IsAlive() { return m_status == PLAYER_ALIVE; }
	
private:
	std::string m_name;
	MatchPlayerState m_status;
};

class MatchTeam
{
public:
	MatchTeam();
	~MatchTeam();
	
	void SetStatus(MatchTeamState status) { m_status = status; }
	MatchTeamState GetStatus() { return m_status; }
	int GetPlayerCount() { return m_players.size(); }
	
	MatchPlayer* GetPlayer(int num);
	
	bool IsAlive() { return m_status == TEAM_ALIVE; }
	
	void AddPlayer(MatchPlayer *player) { m_players.push_back(player); }
	
private:
	std::string m_name;
	std::vector<MatchPlayer *> m_players;
	MatchTeamState m_status;
};

class MatchSystem
{
public:
	MatchSystem(Zone *z);
	~MatchSystem();
	
	// Initialize (Open) Tournament
	void Initialize(int playersperteam, int teamspermatch, Client *c);
	void End();
	
	bool Ready(Client* c);
	
	bool Start(Client *c);
	
	bool Finish(Client *c);
	
	void ClearData();
	
	void SetStateAllPlayers(MatchPlayerState state);
	
	void SetZonePVP(bool val);
	
	MatchTeam* GetPlayerTeam(MatchPlayer *player);
	
	// Message all players
	void MessageAll(int color, std::string msg);
	
	MatchState GetStatus() { return m_matchstate; }
	int GetPlayersPerTeam() { return m_playersperteam; }
	int GetNumTeams() { return m_teams.size(); }
	int GetTeamsPerMatch() { return m_teamspermatch; }
	int GetNumTeamsStaged() { return m_stage.size(); }
	float GetBindX() { return m_bindx; }
	float GetBindY() { return m_bindy; }
	float GetBindZ() { return m_bindz; }

	
	bool IsTeamStaged(int num);
	
	bool IsRunning() { return m_matchstate == MATCH_RUNNING; }
	bool IsInitialized() { return m_matchstate == MATCH_INITIALIZED; }
	bool IsBuffing() { return m_matchstate == MATCH_BUFFING; }
	bool IsBuffingCounting() { return m_matchstate == MATCH_BUFFING_COUNTDOWN; }
	bool IsRunningCounting() { return m_matchstate == MATCH_RUNNING_COUNTDOWN; }
	bool IsActive() { return m_matchstate != MATCH_NONE; }
	bool CanPlayersMatchAttack(std::string name1, std::string name2);
	bool IsTeamed(std::string p1, std::string p2);
	bool IsPlayerInMatch(std::string name);
	
	MatchPlayer* GetPlayer(std::string name);
	
	void AddTeam(std::vector<std::string> players, Client *c);
	void ClearStage() { m_stage.clear(); }
	void Stage(int num) { m_stage.push_back(num); }
	
	void Info(Client *c);
	
	void Process();
	
	int CheckFinish();
	
	// EVENT INPUT
	// Player Death Input
	void Death(std::string dead, std::string killer);
	// Player Left Zone Input
	void Left(std::string name);
	
	void SetBind(float x, float y, float z) { m_bindx = x; m_bindy = y; m_bindz = z; }
	void SetHerald(std::string name);
	
	bool Pell(bool pell) { return m_pell = pell; }
	// Set Buff Period
	bool BuffPeriod(int length) { return m_buffperiod = length; }
	// Set Countdown
	bool Countdown(int length) { return m_countdown = length; }
	
	bool Mana(bool mana) { return m_mana = mana; }
	
	bool Heal(bool heal) { return m_heal = heal; }
	
	bool Sow(bool sow) { return m_sow = sow; }
	
	bool Lev(bool lev) { return m_lev = lev; }
private:
	MatchState m_matchstate;
	
	int m_playersperteam;
	int m_teamspermatch;
	
	std::vector<MatchTeam *> m_teams;
	
	std::vector<int> m_stage;
	
	Zone *m_zone;

	Timer m_processtimer;

	bool m_lev;
	bool m_sow;
	bool m_heal;
	bool m_mana;
	bool m_pell;
	int m_buffperiod;
	int m_countdown;
	int m_countdownremaining;
	
	int m_zoneid;
	float m_bindx;
	float m_bindy;
	float m_bindz;
	
	NPC* m_herald;
};

class PVPStatInterface {
public:
	PVPStatInterface();
	~PVPStatInterface();
	
	void Kill(const char* killer, const char* killee);
	void Damage(const char* source, const char* target, int amount, EQ::skills::SkillType skill);
	void Dispel(const char* source, const char* target, int slots);
	void OverDamage(const char* source, const char* target, int overdamage);
	void LastHit(const char* source, const char* target, int amount);
	
private:
	void SendData(const char* source, const char* target, int type, int value);
	
	uint32 m_sequence;
};

class Zone
{
public:
	static bool Bootup(uint32 iZoneID, uint32 iInstanceID, bool iStaticZone = false);
	static void Shutdown(bool quiet = false);

	Zone(uint32 in_zoneid, uint32 in_instanceid, const char *in_short_name);
	~Zone();

	AA::Ability *GetAlternateAdvancementAbility(int id);
	AA::Ability *GetAlternateAdvancementAbilityByRank(int rank_id);
	AA::Rank *GetAlternateAdvancementRank(int rank_id);
	bool is_zone_time_localized;
	bool AggroLimitReached() { return (aggroedmobs > 10) ? true : false; }
	bool AllowMercs() const { return (allow_mercs); }
	bool CanBind() const { return (can_bind); }
	bool CanCastOutdoor() const { return (can_castoutdoor); } //qadar
	bool CanDoCombat() const { return (can_combat); }
	bool CanLevitate() const { return (can_levitate); } // Magoth78
	bool Depop(bool StartSpawnTimer = false);
	bool did_adventure_actions;
	bool GetAuth(
		uint32 iIP,
		const char *iCharName,
		uint32 *oWID = 0,
		uint32 *oAccID = 0,
		uint32 *oCharID = 0,
		int16 *oStatus = 0,
		char *oLSKey = 0,
		bool *oTellsOff = 0
	);

    std::unordered_map<uint32, std::unique_ptr<Expedition>> expedition_cache;

	bool HasGraveyard();
	bool HasWeather();
	bool Init(bool iStaticZone);
	bool IsCity() const { return (is_city); }
	bool IsHotzone() const { return (is_hotzone); }
	bool IsLoaded();
	bool IsPVPZone() { return pvpzone; }
	bool IsSpellBlocked(uint32 spell_id, const glm::vec3 &location);
	bool IsUCSServerAvailable() { return m_ucss_available; }
    bool IsZone(uint32 zone_id, uint16 instance_id) const;
	bool LoadGroundSpawns();
	bool LoadZoneCFG(const char *filename, uint16 instance_id);
	bool LoadZoneObjects();
	bool Process();
	bool SaveZoneCFG();

	int GetNpcPositionUpdateDistance() const;
	void SetNpcPositionUpdateDistance(int in_npc_position_update_distance);

	char *adv_data;

	const char *GetSpellBlockedMessage(uint32 spell_id, const glm::vec3 &location);

	EQ::Random random;
	EQTime        zone_time;

	ZonePoint *GetClosestZonePoint(const glm::vec3 &location, const char *to_name, Client *client, float max_distance = 40000.0f);

	inline bool BuffTimersSuspended() const { return newzone_data.SuspendBuffs != 0; };
	inline bool HasMap() { return zonemap != nullptr; }
	inline bool HasWaterMap() { return watermap != nullptr; }
	inline bool InstantGrids() { return (!initgrids_timer.Enabled()); }
	inline bool IsStaticZone() { return staticzone; }
	inline const bool IsInstancePersistent() const { return pers_instance; }
	inline const char *GetCipherKey() { return cipher_key; }
	void SetCipherKey(char* key) { cipher_key = key; };
	inline const char *GetFileName() { return file_name; }
	inline const char *GetLongName() { return long_name; }
	inline const char *GetShortName() { return short_name; }
	inline const uint8 GetZoneType() const { return zone_type; }
	inline const uint16 GetInstanceVersion() const { return instanceversion; }
	inline const uint32 &GetMaxClients() { return pMaxClients; }
	inline const uint32 &graveyard_id() { return pgraveyard_id; }
	inline const uint32 &graveyard_zoneid() { return pgraveyard_zoneid; }
	inline const uint32 GetInstanceID() const { return instanceid; }
	inline const uint32 GetZoneID() const { return zoneid; }
	inline glm::vec3 GetSafePoint() { return m_SafePoint; }
	inline glm::vec4 GetGraveyardPoint() { return m_Graveyard; }
	inline std::vector<int> GetGlobalLootTables(NPC *mob) const { return m_global_loot.GetGlobalLootTables(mob); }
	inline Timer *GetInstanceTimer() { return Instance_Timer; }
	inline void AddGlobalLootEntry(GlobalLootEntry &in) { return m_global_loot.AddEntry(in); }
	inline void SetZoneHasCurrentTime(bool time) { zone_has_current_time = time; }
	inline void ShowNPCGlobalLoot(Client *to, NPC *who) { m_global_loot.ShowNPCGlobalLoot(to, who); }
	inline void ShowZoneGlobalLoot(Client *to) { m_global_loot.ShowZoneGlobalLoot(to); }
	int GetZoneTotalBlockedSpells() { return zone_total_blocked_spells; }
	void DumpMerchantList(uint32 npcid);
	int SaveTempItem(uint32 merchantid, uint32 npcid, uint32 item, int32 charges, bool sold = false);
	int32 MobsAggroCount() { return aggroedmobs; }

	IPathfinder                    *pathing;
	LinkedList<NPC_Emote_Struct *> NPCEmoteList;
	LinkedList<Spawn2 *>           spawn2_list;
	LinkedList<ZonePoint *>        zone_point_list;
	Map                            *zonemap;
	MercTemplate *GetMercTemplate(uint32 template_id);
	NewZone_Struct                 newzone_data;
	QGlobalCache *CreateQGlobals()
	{
		qGlobals = new QGlobalCache();
		return qGlobals;
	}
	QGlobalCache *GetQGlobals() { return qGlobals; }
	SpawnConditionManager          spawn_conditions;
	SpawnGroupList                 spawn_group_list;

	std::list<AltCurrencyDefinition_Struct>               AlternateCurrencies;
	std::list<InternalVeteranReward>                      VeteranRewards;
	std::map<uint32, LDoNTrapTemplate *>                  ldon_trap_list;
	std::map<uint32, MercTemplate>                        merc_templates;
	std::map<uint32, NPCType *>                           merctable;
	std::map<uint32, NPCType *>                           npctable;
	std::map<uint32, std::list<LDoNTrapTemplate *> >      ldon_trap_entry_list;
	std::map<uint32, std::list<MerchantList> >            merchanttable;
	std::map<uint32, std::list<MercSpellEntry> >          merc_spells_list;
	std::map<uint32, std::list<MercStanceInfo> >          merc_stance_list;
	std::map<uint32, std::list<TempMerchantList> >        tmpmerchanttable;
	std::map<uint32, std::string>                         adventure_entry_list_flavor;
	std::map<uint32, ZoneEXPModInfo>                      level_exp_mod;

	std::pair<AA::Ability *, AA::Rank *> GetAlternateAdvancementAbilityAndRank(int id, int points_spent);

	std::unordered_map<int, item_tick_struct>             tick_items;
	std::unordered_map<int, std::unique_ptr<AA::Ability>> aa_abilities;
	std::unordered_map<int, std::unique_ptr<AA::Rank>>    aa_ranks;

	time_t weather_timer;
	Timer  spawn2_timer;
	Timer  hot_reload_timer;

	uint8  weather_intensity;
	uint8  zone_weather;
	uint8  loglevelvar;
	uint8  lootvar;
	uint8  merchantvar;
	uint8  tradevar;
	uint32 numzonepoints;
	uint32 CountAuth();
	uint32 CountSpawn2();
	uint32 GetSpawnKillCount(uint32 in_spawnid);
	uint32 GetTempMerchantQuantity(uint32 NPCID, uint32 Slot);
	bool GetFFA() { return ffa; }
	uint8 GetLockout() { return lockout; }
	bool IsSpecialBindLocation(const glm::vec4& location);

	void AddAggroMob() { aggroedmobs++; }
	void AddAuth(ServerZoneIncomingClient_Struct *szic);
	void ChangeWeather();
	void ClearBlockedSpells();
	void ClearNPCTypeCache(int id);
	void CalculateNpcUpdateDistanceSpread();
	void DelAggroMob() { aggroedmobs--; }
	void DeleteQGlobal(std::string name, uint32 npcID, uint32 charID, uint32 zoneID);
	void Despawn(uint32 spawngroupID);
	void DoAdventureActions();
	void DoAdventureAssassinationCountIncrease();
	void DoAdventureCountIncrease();
	void GetMerchantDataForZoneLoad();
	void GetTimeSync();
	void LoadAdventureFlavor();
	void LoadAlternateAdvancement();
	void LoadAlternateCurrencies();
	void LoadZoneBlockedSpells(uint32 zone_id);
	void LoadLDoNTrapEntries();
	void LoadLDoNTraps();
	void LoadLevelEXPMods();
	void LoadMercSpells();
	void LoadMercTemplates();
	void LoadNewMerchantData(uint32 merchantid);
	void LoadNPCEmotes(LinkedList<NPC_Emote_Struct *> *NPCEmoteList);
	void LoadTempMerchantData();
	void LoadTickItems();
	void LoadVeteranRewards();
	void LoadZoneDoors(const char *zone, int16 version);
	void ReloadStaticData();
	void ReloadWorld(uint32 Option);
	void RemoveAuth(const char *iCharName, const char *iLSKey);
	void RemoveAuth(uint32 lsid);
	void Repop(uint32 delay = 0);
	void RepopClose(const glm::vec4 &client_position, uint32 repop_distance);
	void RequestUCSServerStatus();
	void ResetAuth();
	void SetDate(uint16 year, uint8 month, uint8 day, uint8 hour, uint8 minute);
	void SetGraveyard(uint32 zoneid, const glm::vec4 &graveyardPosition);
	void SetInstanceTimer(uint32 new_duration);
	void SetStaticZone(bool sz) { staticzone = sz; }
	void SetTime(uint8 hour, uint8 minute, bool update_world = true);
	void SetUCSServerAvailable(bool ucss_available, uint32 update_timestamp);
	void ShowDisabledSpawnStatus(Mob *client);
	void ShowEnabledSpawnStatus(Mob *client);
	void ShowSpawnStatusByID(Mob *client, uint32 spawnid);
	void SpawnConditionChanged(const SpawnCondition &c, int16 old_value);
	void SpawnStatus(Mob *client);
	void StartShutdownTimer(uint32 set_time = (RuleI(Zone, AutoShutdownDelay)));
	void UpdateHotzone();
	void UpdateQGlobal(uint32 qid, QGlobal newGlobal);
	void weatherSend(Client *client = nullptr);

	bool IsQuestHotReloadQueued() const;
	void SetQuestHotReloadQueued(bool in_quest_hot_reload_queued);

	WaterMap *watermap;
	ZonePoint *GetClosestZonePoint(const glm::vec3 &location, uint32 to, Client *client, float max_distance = 40000.0f);
	ZonePoint *GetClosestZonePointWithoutZone(float x, float y, float z, Client *client, float max_distance = 40000.0f);

	Timer GetInitgridsTimer();
	uint32 GetInstanceTimeRemaining() const;
	void SetInstanceTimeRemaining(uint32 instance_time_remaining);

	/**
	 * GMSay Callback for LogSys
	 *
	 * @param log_category
	 * @param message
	 */
	static void GMSayHookCallBackProcess(uint16 log_category, std::string message)
	{
		/**
		 * Cut messages down to 4000 max to prevent client crash
		 */
		if (!message.empty()) {
			message = message.substr(0, 4000);
		}

		/**
		 * Replace Occurrences of % or MessageStatus will crash
		 */
		find_replace(message, std::string("%"), std::string("."));

		if (message.find('\n') != std::string::npos) {
			auto message_split = SplitString(message, '\n');
			entity_list.MessageStatus(
				0,
				80,
				LogSys.GetGMSayColorFromCategory(log_category),
				"%s",
				message_split[0].c_str()
			);

			for (size_t iter = 1; iter < message_split.size(); ++iter) {
				entity_list.MessageStatus(
					0,
					80,
					LogSys.GetGMSayColorFromCategory(log_category),
					"--- %s",
					message_split[iter].c_str()
				);
			}
		}
		else {
			entity_list.MessageStatus(0, 80, LogSys.GetGMSayColorFromCategory(log_category), "%s", message.c_str());
		}
	}

	double GetMaxMovementUpdateRange() const { return max_movement_update_range; }

	/**
	 * Modding hooks
	 */
	void mod_init();
	void mod_repop();
	
	EventSystem *m_eventsystem;
	MatchSystem *m_matchsystem;
	
	void LoadClientPlug(std::string name);
	
	void AddPlugEntry(std::string name);
	void RemovePlugEntry(std::string name);
	
	PVPStatInterface* m_pvpstatinterface;
  
	void ForceRepop();
	void InitiateRepop(int time);

private:
	bool      allow_mercs;
	bool      can_bind;
	bool      can_castoutdoor;
	bool      can_combat;
	bool      can_levitate;
	bool      is_city;
	bool      is_hotzone;
	bool      pers_instance;
	bool      pvpzone;
	bool      m_ucss_available;
	bool      staticzone;
	bool      zone_has_current_time;
	bool      quest_hot_reload_queued;

private:
	char      *cipher_key;
	double    max_movement_update_range;
	char      *long_name;
	char      *map_name;
	char      *short_name;
	char      file_name[16];
	glm::vec3 m_SafePoint;
	glm::vec4 m_Graveyard;	
	int       default_ruleset;
	int       zone_total_blocked_spells;
	int       npc_position_update_distance;
	int32     aggroedmobs;
	uint8     zone_type;
	uint16    instanceversion;
	uint32    instanceid;
	uint32    instance_time_remaining;
	uint32    pgraveyard_id, pgraveyard_zoneid;
	uint32    pMaxClients;
	uint32    zoneid;
	uint32    m_last_ucss_update;
	uint32    pQueuedMerchantsWorkID;
	uint32    pQueuedTempMerchantsWorkID;

	GlobalLootManager                   m_global_loot;
	LinkedList<ZoneClientAuth_Struct *> client_auth_list;
	MobMovementManager                  *mMovementManager;
	QGlobalCache                        *qGlobals;
	Timer                               *Instance_Shutdown_Timer;
	Timer                               *Instance_Timer;
	Timer                               *Instance_Warning_timer;
	Timer                               *Weather_Timer;
	Timer                               autoshutdown_timer;
	Timer                               clientauth_timer;
	Timer                               hotzone_timer;
	Timer                               checkcoprse_timer;
	Timer                               initgrids_timer;    //delayed loading of initial grids.
	Timer                               qglobal_purge_timer;
	Timer								plug_check_timer;
	Timer								checkcorpse_timer;
	Timer								repop_timer;
	ZoneSpellsBlocked                   *blocked_spells;
	bool	ffa;
	uint8	lockout;

	std::list<PlugEntry*> plug_entries;

};

#endif

