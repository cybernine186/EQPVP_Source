#include "client.h"


uint32 SetStartingSkills(SharedDatabase* db, PlayerProfile_Struct* pp, uint8 client_version)
{

	for (uint32 i = 0; i <= EQ::skills::HIGHEST_SKILL; ++i) {
		if (pp->skills[i] == 0) {
			// Skip specialized, tradeskills (fishing excluded), Alcohol Tolerance, and Bind Wound
			if (EQ::skills::IsSpecializedSkill((EQ::skills::SkillType)i) ||
				(EQ::skills::IsTradeskill((EQ::skills::SkillType)i) && i != EQ::skills::SkillFishing) ||
				i == EQ::skills::SkillAlcoholTolerance || i == EQ::skills::SkillBindWound)
				continue;

			pp->skills[i] = db->GetSkillCap(pp->class_, (EQ::skills::SkillType)i, 1);

			if (pp->skills[i] == 0) {
				GetRaceStartingSkills(pp->skills[i], pp->race);
			}
		}
	}

	if (client_version < static_cast<uint8>(EQ::versions::ClientVersion::RoF2) && pp->class_ == BERSERKER) {
		pp->skills[EQ::skills::Skill1HPiercing] = pp->skills[EQ::skills::Skill2HPiercing];
		pp->skills[EQ::skills::Skill2HPiercing] = 0;
	}
}

uint32 SetStartingLanguages(PlayerProfile_Struct* pp)
{

	for (int8 lang = 0; lang <= MAX_PP_LANGUAGE; lang++) {
		pp->languages[lang] = GetRacialLanguages(lang, pp->race);
		pp->languages[lang] = GetClassLanguages(lang, pp->class_);
	}
}

/*	EQ::skills::SkillType sk;
	for (sk = EQ::skills::Skill1HBlunt; sk <= EQ::skills::HIGHEST_SKILL; sk = (EQ::skills::SkillType)(sk + 1)) {
		GetRaceStartingSkills(sk, race);
	}

	for (int8 lang = 0; lang <= 27; lang++) {
		GetRacialLanguages(lang, race);
		GetClassLanguages(lang, class_);
	}
*/

uint32 GetRaceStartingSkills(uint32 skill, uint32 race)
{

	uint32 value = 0;
	switch (skill)
	{
	case EQ::skills::SkillForage:
		if (race == WOOD_ELF || race == IKSAR) {
			value = 50;
		}
		break;
	case EQ::skills::SkillHide:
		if (race == DARK_ELF || race == HALFLING || race == WOOD_ELF)
		{
			value = 50;
			break;
		}
		break;
	case EQ::skills::SkillSneak:
		if (race == HALFLING || race == VAHSHIR) {
			value = 50;
		}
		break;
	case EQ::skills::SkillSwimming:
		if (race == FROGLOK) {
			value = 125;
		}
		else if (race == IKSAR) {
			value = 100;
		}
		break;
	case EQ::skills::SkillTinkering:
		if (race == GNOME) {
			value = 50;
		}
		break;
	case EQ::skills::SkillSafeFall:
		if (race == VAHSHIR) {
			value = 50;
		}
		break;
	default:
		value = 0;
		break;
	}

	return value;
}

uint32 GetRacialLanguages(uint8 language, uint32 race)
{

	uint32 value = 0;
	switch (language)
	{
	case LANG_COMMON_TONGUE: {
		switch (race)
		{
		case IKSAR:
			value = RuleI(Character, IksarCommonTongue);
			break;
		case OGRE:
			value = RuleI(Character, OgreCommonTongue);
			break;
		case TROLL:
			value = RuleI(Character, TrollCommonTongue);
			break;
		default:
			value = 100;
			break;
		}
		break;
	case LANG_BARBARIAN:
		if (race == BARBARIAN) {
			value = 100;
		}
		break;
	case LANG_DARK_ELVISH:
		if (race == DARK_ELF) {
			value = 100;
		}
		else if (race == HIGH_ELF) {
			value = 25;
		}
		break;
	case LANG_DARK_SPEECH:
		if (race == DARK_ELF || race == IKSAR || race == TROLL || race == OGRE) {
			value = 100;
		}
		break;
	case LANG_ELDER_ELVISH:
		if (race == DARK_ELF) {
			value = 100;
		}
		else if (race == HIGH_ELF) {
			value = 25;
		}
		break;
	case LANG_ELVISH:
		if (race == DARK_ELF) {
			value = 25;
		}
		else if (race == HALF_ELF || race == HIGH_ELF || race == WOOD_ELF) {
			value = 100;
		}
		break;
	case LANG_DWARVISH:
		if (race == DWARF) {
			value = 100;
		}
		else if (race == GNOME) {
			value = 25;
		}
		break;
	case LANG_GNOMISH:
		if (race == DWARF) {
			value = 25;
		}
		else if (race == GNOME) {
			value = 100;
		}
		break;
	}
	case LANG_ERUDIAN:
		if (race == ERUDITE) {
			value = 100;
		}
		else if (race == VAHSHIR) {
			value = 25;
		}
		break;
	case LANG_FROGLOK:
		if (race == FROGLOK) {
			value = 100;
		}
		break;
	case LANG_TROLL:
		if (race == FROGLOK) {
			value = 25;
		}
		else if (race == TROLL) {
			value = 100;
		}
		break;
	case LANG_HALFLING:
		if (race == HALFLING) {
			value = 100;
		}
		break;
	case LANG_LIZARDMAN:
		if (race == IKSAR) {
			value = 100;
		}
		break;
	case LANG_OGRE:
		if (race == OGRE) {
			value = 100;
		}
		break;
	case LANG_COMBINE_TONGUE:
		if (race == VAHSHIR) {
			value = 100;
		}
		break;
	case LANG_VAH_SHIR:
		if (race == VAHSHIR) {
			value = 100;
		}
		break;
	case LANG_ELDER_DRAGON:
		if (race == DRAKKIN) {
			value = 100;
		}
		break;
	case LANG_DRAGON:
		if (race == DRAKKIN) {
			value = 100;
		}
		break;
	default:
		value = 0;
	}

	return value;
}

uint32 GetClassLanguages(uint8 language, uint32 class_)
{
	uint32 value = 0;
	switch (language)
	{
	case LANG_THIEVES_CANT:
		if (class_ == ROGUE) {
			value = 100;
		}
		break;
	}

	return value;
}
