#include "client.h"

void SetRaceStartingSkills(PlayerProfile_Struct* pp)
{
	switch (pp->race)
	{
	case BARBARIAN:
	case DWARF:
	case ERUDITE:
	case HALF_ELF:
	case HIGH_ELF:
	case HUMAN:
	case OGRE:
	case TROLL:
	case DRAKKIN:	//Drakkin are supposed to get a starting AA Skill
	{
		// No Race Specific Skills
		break;
	}
	case DARK_ELF:
	{
		pp->skills[EQ::skills::SkillHide] = 50;
		break;
	}
	case FROGLOK:
	{
		pp->skills[EQ::skills::SkillSwimming] = 125;
		break;
	}
	case GNOME:
	{
		pp->skills[EQ::skills::SkillTinkering] = 50;
		break;
	}
	case HALFLING:
	{
		pp->skills[EQ::skills::SkillHide] = 50;
		pp->skills[EQ::skills::SkillSneak] = 50;
		break;
	}
	case IKSAR:
	{
		pp->skills[EQ::skills::SkillForage] = 50;
		pp->skills[EQ::skills::SkillSwimming] = 100;
		break;
	}
	case WOOD_ELF:
	{
		pp->skills[EQ::skills::SkillForage] = 50;
		pp->skills[EQ::skills::SkillHide] = 50;
		break;
	}
	case VAHSHIR:
	{
		pp->skills[EQ::skills::SkillSafeFall] = 50;
		pp->skills[EQ::skills::SkillSneak] = 50;
		break;
	}
	}
}

void SetRacialLanguages(PlayerProfile_Struct* pp)
{
	switch (pp->race)
	{
	case BARBARIAN:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_BARBARIAN] = 100;
		break;
	}
	case DARK_ELF:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_DARK_ELVISH] = 100;
		pp->languages[LANG_DARK_SPEECH] = 100;
		pp->languages[LANG_ELDER_ELVISH] = 100;
		pp->languages[LANG_ELVISH] = 25;
		break;
	}
	case DWARF:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_DWARVISH] = 100;
		pp->languages[LANG_GNOMISH] = 25;
		break;
	}
	case ERUDITE:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_ERUDIAN] = 100;
		break;
	}
	case FROGLOK:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_FROGLOK] = 100;
		pp->languages[LANG_TROLL] = 25;
		break;
	}
	case GNOME:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_DWARVISH] = 25;
		pp->languages[LANG_GNOMISH] = 100;
		break;
	}
	case HALF_ELF:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_ELVISH] = 100;
		break;
	}
	case HALFLING:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_HALFLING] = 100;
		break;
	}
	case HIGH_ELF:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_DARK_ELVISH] = 25;
		pp->languages[LANG_ELDER_ELVISH] = 25;
		pp->languages[LANG_ELVISH] = 100;
		break;
	}
	case HUMAN:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		break;
	}
	case IKSAR:
	{
		pp->languages[LANG_COMMON_TONGUE] = RuleI(Character, IksarCommonTongue);
		pp->languages[LANG_DARK_SPEECH] = 100;
		pp->languages[LANG_LIZARDMAN] = 100;
		break;
	}
	case OGRE:
	{
		pp->languages[LANG_COMMON_TONGUE] = RuleI(Character, OgreCommonTongue);
		pp->languages[LANG_DARK_SPEECH] = 100;
		pp->languages[LANG_OGRE] = 100;
		break;
	}
	case TROLL:
	{
		pp->languages[LANG_COMMON_TONGUE] = RuleI(Character, TrollCommonTongue);
		pp->languages[LANG_DARK_SPEECH] = 100;
		pp->languages[LANG_TROLL] = 100;
		break;
	}
	case WOOD_ELF:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_ELVISH] = 100;
		break;
	}
	case VAHSHIR:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_COMBINE_TONGUE] = 100;
		pp->languages[LANG_ERUDIAN] = 25;
		pp->languages[LANG_VAH_SHIR] = 100;
		break;
	}
	case DRAKKIN:
	{
		pp->languages[LANG_COMMON_TONGUE] = 100;
		pp->languages[LANG_ELDER_DRAGON] = 100;
		pp->languages[LANG_DRAGON] = 100;
		break;
	}
	}
}

void SetClassLanguages(PlayerProfile_Struct* pp)
{
	// we only need to handle one class, but custom server might want to do more
	switch (pp->class_) {
	case ROGUE:
		pp->languages[LANG_THIEVES_CANT] = 100;
		break;
	default:
		break;
	}
}
