/* The UltimaHacks switches (platform/hacks.h): their state, hacks.cfg, the command line and
 * the menu F11 opens over the game.
 *
 * The switches are read and changed on the game thread only (the menu runs inside plat_pump),
 * except at start-up, before any program runs, when main() loads them.
 *
 * The menu is drawn as an 80x25 text screen, as the DOS game's own setup program was:
 *
 *   UltimaHacks for Ultima VII ...                         (title)
 *   [x] Keep moving         q keeps the Avatar walking     (one row per switch, scrolling)
 *   ...
 *   ----------------------------------------------------------------------------------
 *   the selected switch's help, two lines
 *   Up/Down choose  Space toggle  A all on  N all off  Esc close    (key bar)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "backend.h"
#include "hackstab.h"

#define CONFIG_NAME "hacks.cfg"

#define COLUMNS 80
#define ROWS 25
#define LIST_TOP 2
#define LIST_ROWS 18
#define RULE_ROW (LIST_TOP + LIST_ROWS)
#define HELP_ROW (RULE_ROW + 1)
#define HELP_LINES 3
#define KEY_ROW (ROWS - 1)
#define LABEL_COL 6
#define SUMMARY_COL 30

/* Colours: VGA attributes, background << 4 | foreground. */
#define ATTR_SCREEN 0x17
#define ATTR_BAR 0x70
#define ATTR_SELECTED 0x30
#define ATTR_ON 0x1E
#define ATTR_SUMMARY 0x1B
#define ATTR_HELP 0x1F
#define ATTR_NOTE 0x1A

static bool state[HACK_COUNT];
static bool changed_by_menu;

static const hack_info *find_info(int16_t hack)
{
	for (int i = 0; i < hack_table_count; i++) {
		if (hack_table[i].hack == hack)
			return &hack_table[i];
	}
	return NULL;
}

static const hack_info *find_name(const char *name, size_t length)
{
	for (int i = 0; i < hack_table_count; i++) {
		if (strlen(hack_table[i].name) == length && strncmp(hack_table[i].name, name, length) == 0)
			return &hack_table[i];
	}
	return NULL;
}

int16_t plat_hack(int16_t hack)
{
	return hack >= 0 && hack < HACK_COUNT && state[hack];
}

/* ---- hacks.cfg ---- */

static bool config_path(char *path, size_t size)
{
	int n = snprintf(path, size, "%s/%s", files_root(), CONFIG_NAME);

	return n > 0 && (size_t) n < size;
}

/* Lines of name=0 or name=1; others are ignored. */
void hacks_load(void)
{
	char path[1024], line[256];
	FILE *f;

	if (!config_path(path, sizeof path) || (f = fopen(path, "r")) == NULL)
		return;
	while (fgets(line, sizeof line, f) != NULL) {
		char *equals = strchr(line, '=');
		const hack_info *info;

		if (line[0] == '#' || equals == NULL)
			continue;
		info = find_name(line, (size_t) (equals - line));
		if (info != NULL)
			state[info->hack] = atoi(equals + 1) != 0;
	}
	fclose(f);
}

static void save(void)
{
	char path[1024];
	FILE *f;

	if (!config_path(path, sizeof path) || (f = fopen(path, "w")) == NULL) {
		plat_log("u7: could not write " CONFIG_NAME " in the game folder\n");
		return;
	}
	fputs("# UltimaHacks switches (F11 in the game changes them): 1 on, 0 off\n", f);
	for (int i = 0; i < hack_table_count; i++)
		fprintf(f, "%s=%d\n", hack_table[i].name, state[hack_table[i].hack] ? 1 : 0);
	fclose(f);
}

/* ---- The command line ---- */

static void list_and_exit(void)
{
	printf("UltimaHacks switches (all off unless turned on; F11 in the game shows them):\n\n");
	for (int i = 0; i < hack_table_count; i++)
		printf("  %-20s %s%s\n", hack_table[i].name, hack_table[i].summary,
			hack_table[i].kind == HACK_KIND_GAMEPLAY ? " (changes play)" : "");
	printf("\n--hack NAME[,NAME...] turns them on for this run, --no-hack NAME[,...] off;\n"
		"NAME may be \"all\". The menu saves its choices to " CONFIG_NAME " in the game folder.\n");
	exit(0);
}

static struct {
	const char *names;
	bool on;
} pending[64];
static int pending_count;

bool hacks_take_option(int argc, char **argv, int *i)
{
	bool on;

	if (strcmp(argv[*i], "--hack") == 0)
		on = true;
	else if (strcmp(argv[*i], "--no-hack") == 0)
		on = false;
	else
		return false;
	if (*i + 1 >= argc) {
		fprintf(stderr, "%s needs a name; --hack list lists them.\n", argv[*i]);
		exit(1);
	}
	++*i;
	if (strcmp(argv[*i], "list") == 0)
		list_and_exit();
	if (pending_count < (int) (sizeof pending / sizeof *pending)) {
		pending[pending_count].names = argv[*i];
		pending[pending_count].on = on;
		pending_count++;
	}
	return true;
}

/* After hacks_load: the command line wins for this run. */
void hacks_apply_options(void)
{
	for (int p = 0; p < pending_count; p++) {
		const char *name = pending[p].names;

		while (*name != '\0') {
			size_t length = strcspn(name, ",");
			const hack_info *info = find_name(name, length);

			if (length == 3 && strncmp(name, "all", 3) == 0) {
				for (int i = 0; i < hack_table_count; i++)
					state[hack_table[i].hack] = pending[p].on;
			} else if (info != NULL) {
				state[info->hack] = pending[p].on;
			} else {
				fprintf(stderr, "Unknown hack \"%.*s\"; --hack list lists them.\n",
					(int) length, name);
				exit(1);
			}
			name += length;
			if (*name == ',')
				name++;
		}
	}
}

void hacks_log(void)
{
	char line[1024] = "";

	for (int i = 0; i < hack_table_count; i++) {
		if (!state[hack_table[i].hack])
			continue;
		if (line[0] != '\0')
			strncat(line, ", ", sizeof line - strlen(line) - 1);
		strncat(line, hack_table[i].name, sizeof line - strlen(line) - 1);
	}
	if (line[0] != '\0')
		fprintf(stderr, "u7: hacks: %s\n", line);
}

/* ---- The menu ---- */

static uint16_t cells[COLUMNS * ROWS];

static void put(int col, int row, uint8_t attr, const char *text)
{
	for (; *text != '\0' && col < COLUMNS; text++, col++) {
		if (col >= 0)
			cells[row * COLUMNS + col] = (uint16_t) (attr << 8 | (uint8_t) *text);
	}
}

static void fill(int row, uint8_t attr, char ch)
{
	for (int col = 0; col < COLUMNS; col++)
		cells[row * COLUMNS + col] = (uint16_t) (attr << 8 | (uint8_t) ch);
}

/* Wraps text into the help lines from row, at most lines of width columns. */
static int put_wrapped(int row, int lines, uint8_t attr, const char *text)
{
	const int width = COLUMNS - 4;

	while (*text != '\0' && lines > 0) {
		int length = (int) strlen(text);
		char buffer[COLUMNS + 1];

		if (length > width) {
			length = width;
			while (length > 0 && text[length] != ' ')
				length--;
			if (length == 0)
				length = width;
		}
		memcpy(buffer, text, (size_t) length);
		buffer[length] = '\0';
		put(2, row, attr, buffer);
		text += length;
		while (*text == ' ')
			text++;
		row++;
		lines--;
	}
	return row;
}

static const char *kind_note(const hack_info *info)
{
	switch (info->kind) {
	case HACK_KIND_GAMEPLAY: return "Changes how the game plays.";
	case HACK_KIND_FIX: return "A fix for a bug in the original.";
	case HACK_KIND_CHEAT: return "For the cheat keys.";
	default: return "";
	}
}

static void draw(int selected, int top)
{
	char title[COLUMNS + 1];
	const hack_info *info = &hack_table[selected];
	int row;

	for (row = 0; row < ROWS; row++)
		fill(row, ATTR_SCREEN, ' ');
	fill(0, ATTR_BAR, ' ');
	snprintf(title, sizeof title, "UltimaHacks for %s", hack_game_title);
	put((COLUMNS - (int) strlen(title)) / 2, 0, ATTR_BAR, title);

	for (row = 0; row < LIST_ROWS && top + row < hack_table_count; row++) {
		const hack_info *h = &hack_table[top + row];
		bool on = state[h->hack];
		int y = LIST_TOP + row;

		if (top + row == selected) {
			fill(y, ATTR_SELECTED, ' ');
			put(2, y, ATTR_SELECTED, on ? "[x]" : "[ ]");
			put(LABEL_COL, y, ATTR_SELECTED, h->label);
			put(SUMMARY_COL, y, ATTR_SELECTED, h->summary);
		} else {
			put(2, y, on ? ATTR_ON : ATTR_SCREEN, on ? "[x]" : "[ ]");
			put(LABEL_COL, y, on ? ATTR_ON : ATTR_SCREEN, h->label);
			put(SUMMARY_COL, y, ATTR_SUMMARY, h->summary);
		}
	}
	if (top > 0)
		put(COLUMNS - 3, LIST_TOP, ATTR_NOTE, "\x18");
	if (top + LIST_ROWS < hack_table_count)
		put(COLUMNS - 3, LIST_TOP + LIST_ROWS - 1, ATTR_NOTE, "\x19");

	fill(RULE_ROW, ATTR_SCREEN, (char) 0xC4);
	row = put_wrapped(HELP_ROW, HELP_LINES, ATTR_HELP, info->help);
	if (row < HELP_ROW + HELP_LINES)
		put_wrapped(row, HELP_ROW + HELP_LINES - row, ATTR_NOTE, kind_note(info));

	fill(KEY_ROW, ATTR_BAR, ' ');
	put(1, KEY_ROW, ATTR_BAR,
		"\x18\x19 choose  Space toggle  A all on  N all off  Esc close  (saved in hacks.cfg)");
	video_show_text(cells, -1, -1);
}

static void set_all(bool on)
{
	for (int i = 0; i < hack_table_count; i++)
		state[hack_table[i].hack] = on;
}

/* Runs the menu until it is closed; the game waits meanwhile. */
void hacks_menu_run(void)
{
	static int selected;
	int top = 0;
	bool open = true;
	menu_input in;

	if (hack_table_count == 0)
		return;
	if (selected >= hack_table_count)
		selected = 0;
	changed_by_menu = false;
	while (open) {
		if (selected < top)
			top = selected;
		if (selected >= top + LIST_ROWS)
			top = selected - LIST_ROWS + 1;
		draw(selected, top);
		while (!events_menu_poll(&in)) {
			/* a test script can drive the menu too */
			if (test_input_active())
				test_input_poll();
			backend_sleep(10);
		}

		if (in.kind == MENU_CLICK) {
			int row = in.y * ROWS / 200 - LIST_TOP;

			if (row >= 0 && row < LIST_ROWS && top + row < hack_table_count) {
				selected = top + row;
				state[hack_table[selected].hack] = !state[hack_table[selected].hack];
				changed_by_menu = true;
			}
			continue;
		}
		if (in.kind == MENU_WHEEL) {
			selected += in.y > 0 ? -1 : 1;
		} else if (in.kind == MENU_KEY) {
			switch (in.key) {
			case MTY_KEY_ESCAPE: case MTY_KEY_F11:
				open = false;
				break;
			case MTY_KEY_UP: case MTY_KEY_NP_8:
				selected--;
				break;
			case MTY_KEY_DOWN: case MTY_KEY_NP_2:
				selected++;
				break;
			case MTY_KEY_PAGE_UP: case MTY_KEY_NP_9:
				selected -= LIST_ROWS;
				break;
			case MTY_KEY_PAGE_DOWN: case MTY_KEY_NP_3:
				selected += LIST_ROWS;
				break;
			case MTY_KEY_HOME: case MTY_KEY_NP_7:
				selected = 0;
				break;
			case MTY_KEY_END: case MTY_KEY_NP_1:
				selected = hack_table_count - 1;
				break;
			case MTY_KEY_SPACE: case MTY_KEY_ENTER: case MTY_KEY_NP_ENTER:
			case MTY_KEY_LEFT: case MTY_KEY_RIGHT:
				state[hack_table[selected].hack] = !state[hack_table[selected].hack];
				changed_by_menu = true;
				break;
			case MTY_KEY_A:
				set_all(true);
				changed_by_menu = true;
				break;
			case MTY_KEY_N:
				set_all(false);
				changed_by_menu = true;
				break;
			default:
				/* macOS: Cmd+, closes it as it opens it */
				if (in.key == MTY_KEY_COMMA && (in.mod & MTY_MOD_WIN))
					open = false;
				break;
			}
		}
		if (selected < 0)
			selected = 0;
		if (selected >= hack_table_count)
			selected = hack_table_count - 1;
	}
	if (changed_by_menu) {
		save();
		hacks_log();
	}
	video_show_game();
}

const char *hacks_name(int16_t hack)
{
	const hack_info *info = find_info(hack);

	return info != NULL ? info->name : "";
}
