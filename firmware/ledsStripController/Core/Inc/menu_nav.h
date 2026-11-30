//order and groups of the main menu and of the setup menu, moves along a list with hidden rows.
//Pure logic: no HAL, no globals. Also built by the host test.
//The rows keep their numbers in the code: only the order they are shown in is set here.
#ifndef INC_MENU_NAV_H_
#define INC_MENU_NAV_H_
	#include <stdint.h>

	#define MAIN_MENU_ROWS	21
	#define SETUP_MENU_ROWS	39
	#define MAIN_MENU_GROUPS	5
	#define SETUP_MENU_GROUPS	6
	#define NAV_NEXT_GROUP	2	//delta for the strong press down
	#define NAV_HOME		(-2)	//delta for the strong press up

	//row shown at each position, and the group that row belongs to (same index)
	extern const uint8_t mainMenuOrder[MAIN_MENU_ROWS], mainMenuGroup[MAIN_MENU_ROWS];
	extern const uint8_t setupMenuOrder[SETUP_MENU_ROWS], setupMenuGroup[SETUP_MENU_ROWS];
	extern const char setupGroupLetter[SETUP_MENU_GROUPS]; //' ', S screen, E engine, A assistants, C comfort, V service
	extern const char * const setupGroupName[SETUP_MENU_GROUPS], * const mainGroupName[MAIN_MENU_GROUPS]; //shown for a moment after a jump

	uint8_t navFind(const uint8_t *order, uint8_t n, uint8_t row);	//position of a row, 0 if it is not in the list
	//next (dir 1) or previous (dir -1) shown position, wraps at both ends. vis: one byte per position, NULL = all shown
	uint8_t navStep(const uint8_t *vis, uint8_t n, uint8_t pos, int8_t dir);
	//dir 1: first shown position of the next group. dir -1: start of this group, or of the previous one when already there.
	//At least minSteps and never more than maxSteps shown positions away.
	uint8_t navJump(const uint8_t *group, const uint8_t *vis, uint8_t n, uint8_t pos, int8_t dir, uint8_t minSteps, uint8_t maxSteps);
	void navTitle(uint8_t *line, uint8_t len, const char *name);	//"== NAME ==" padded with spaces
	//index (from 1) and count of the shown positions; with group, only the positions of the group of pos
	void navPosition(const uint8_t *group, const uint8_t *vis, uint8_t n, uint8_t pos, uint8_t *index, uint8_t *count);
	//"S2/10" or "2/13", right aligned in the six characters at the end of the 24 character line.
	//Nothing is written over text already there.
	void navTail(uint8_t *tail6, char letter, uint8_t index, uint8_t count);
#endif
