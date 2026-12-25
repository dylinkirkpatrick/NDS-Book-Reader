// DSi Book Reader 1.0 by Dylin Kirkpatrick
// Reads .txt files from /books on the SD card.
// Built with BlocksDS (Wonderful Toolchain).
#include <nds.h>
#include <fat.h>
#include <dirent.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>

#define APP_NAME "DSi Book Reader"
#define APP_VERSION "1.0"
#define APP_AUTHOR "Dylin Kirkpatrick"

#define COLS 31          // text columns used (screen is 32)
#define ROWS 24          // rows per screen
#define MAX_BOOKS 100
#define MAX_PAGES 20000

static PrintConsole top, bottom;
static char books[MAX_BOOKS][256];
static long pages[MAX_PAGES];   // file offset where each page starts

// Read one character, turning UTF-8 punctuation into plain ASCII
static int next_char(FILE *f)
{
    int c = fgetc(f);
    if (c == EOF || c < 0x80) return c;

    int extra = (c >= 0xF0) ? 3 : (c >= 0xE0) ? 2 : (c >= 0xC0) ? 1 : 0;
    long cp = c & (0x3F >> extra);
    for (int i = 0; i < extra; i++)
        cp = (cp << 6) | (fgetc(f) & 0x3F);

    if (cp == 0xFEFF) return next_char(f);          // byte order mark
    if (cp == 0x2018 || cp == 0x2019) return '\'';
    if (cp == 0x201C || cp == 0x201D) return '"';
    if (cp == 0x2013 || cp == 0x2014) return '-';
    if (cp == 0x2026) return '.';
    if (cp == 0x00A0) return ' ';
    return '?';
}

static void put_line(int row, const char *text)
{
    consoleSelect(row < ROWS ? &top : &bottom);
    printf("\x1b[%d;0H%s", row % ROWS, text);
}

// Lay out one page starting at 'start'. Returns where the next page starts.
// Returns -1 if this is the last page.
static long layout(FILE *f, long start, bool draw)
{
    char line[COLS + 1] = "", word[COLS + 1];
    int row = 0, len = 0, newlines = 0;

    fseek(f, start, SEEK_SET);

    while (row < ROWS * 2) {
        long word_start = ftell(f);
        int c = next_char(f);

        if (c == EOF) break;
        if (c == '\n') {
            // A blank line is a paragraph break; a single newline is a space
            if (++newlines == 2) {
                if (len) {
                    if (draw) put_line(row, line);
                    row++;
                    len = 0;
                    line[0] = 0;
                }
                if (row > 0) row++;
            }
            continue;
        }
        if (c == ' ' || c == '\t' || c == '\r') continue;
        newlines = 0;

        // Collect the rest of the word
        int n = 0;
        word[n++] = c;
        while (n < COLS) {
            long before = ftell(f);
            c = next_char(f);
            if (c == EOF) break;
            if (c == ' ' || c == '\n' || c == '\t' || c == '\r') {
                fseek(f, before, SEEK_SET);
                break;
            }
            word[n++] = c;
        }
        word[n] = 0;

        if (len && len + 1 + n > COLS) {
            if (draw) put_line(row, line);
            row++;
            len = 0;
            line[0] = 0;
            if (row >= ROWS * 2) return word_start;
        }
        if (len) line[len++] = ' ';
        strcpy(line + len, word);
        len += n;
    }

    if (row >= ROWS * 2) return ftell(f);
    if (len && draw) put_line(row, line);
    return -1;
}

static void clear_screens(void)
{
    consoleSelect(&top);
    consoleClear();
    consoleSelect(&bottom);
    consoleClear();
}

static u32 wait_key(void)
{
    while (1) {
        swiWaitForVBlank();
        scanKeys();
        u32 k = keysDown();
        if (k) return k;
    }
}

static void read_book(const char *name)
{
    char path[300], mark[310];
    snprintf(path, sizeof(path), "/books/%s", name);
    snprintf(mark, sizeof(mark), "%s.pos", path);

    FILE *f = fopen(path, "rb");
    if (!f) return;

    long saved = 0;
    FILE *m = fopen(mark, "r");
    if (m) {
        if (fscanf(m, "%ld", &saved) != 1) saved = 0;
        fclose(m);
    }

    // Rebuild page positions up to the bookmark so "back" works
    int page = 0;
    pages[0] = 0;
    clear_screens();
    printf("Opening...");
    while (pages[page] < saved && page < MAX_PAGES - 1) {
        long next = layout(f, pages[page], false);
        if (next < 0) break;
        pages[++page] = next;
    }

    while (1) {
        clear_screens();
        long next = layout(f, pages[page], true);
        u32 k = wait_key();

        if ((k & (KEY_A | KEY_R | KEY_RIGHT)) && next >= 0 && page < MAX_PAGES - 1)
            pages[++page] = next;
        else if ((k & (KEY_Y | KEY_L | KEY_LEFT)) && page > 0)
            page--;
        else if (k & KEY_B) {
            m = fopen(mark, "w");
            if (m) {
                fprintf(m, "%ld", pages[page]);
                fclose(m);
            }
            break;
        }
    }
    fclose(f);
}

int main(void)
{
    videoSetMode(MODE_0_2D);
    videoSetModeSub(MODE_0_2D);
    vramSetBankA(VRAM_A_MAIN_BG);
    vramSetBankC(VRAM_C_SUB_BG);
    consoleInit(&top, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, true, true);
    consoleInit(&bottom, 0, BgType_Text4bpp, BgSize_T_256x256, 31, 0, false, true);

    consoleSelect(&top);
    if (!fatInitDefault()) {
        printf("Can't open the SD card.");
        while (1) swiWaitForVBlank();
    }

    int count = 0;
    DIR *dir = opendir("/books");
    if (dir) {
        struct dirent *e;
        while ((e = readdir(dir)) && count < MAX_BOOKS) {
            const char *ext = strrchr(e->d_name, '.');
            if (ext && strcasecmp(ext, ".txt") == 0)
                snprintf(books[count++], sizeof(books[0]), "%s", e->d_name);
        }
        closedir(dir);
    }
    if (count == 0) {
        printf("No .txt files in /books");
        while (1) swiWaitForVBlank();
    }

    int sel = 0;
    while (1) {
        clear_screens();
        consoleSelect(&top);
        printf("%s %s\nby %s\n\n", APP_NAME, APP_VERSION, APP_AUTHOR);
        printf("Up/Down: choose   A: open\n\n");
        printf("In a book:\n A/R: next page\n Y/L: previous page\n B: save place and exit");

        consoleSelect(&bottom);
        int first = sel / ROWS * ROWS;
        for (int i = first; i < count && i < first + ROWS; i++)
            printf("\x1b[%d;0H%c%.30s", i - first, i == sel ? '>' : ' ', books[i]);

        u32 k = wait_key();
        if (k & KEY_DOWN) sel = (sel + 1) % count;
        if (k & KEY_UP) sel = (sel + count - 1) % count;
        if (k & KEY_A) read_book(books[sel]);
    }
}
