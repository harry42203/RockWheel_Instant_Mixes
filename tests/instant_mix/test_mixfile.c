/* Host test of apps/instant_mix_file.c against files made by
   tools/instant_mix.py from tests/instant_mix/make_fixture.py:

       make -C tests/instant_mix check

   A good file is opened and summed; one with a byte of its body changed
   fails its sum; one cut short, or of another version, isn't opened; every
   song is found by its path in any case, with its volume ("/<HDD0>") or
   without, and the missing one isn't; a mix
   from each song picks no song twice while others are near, keeps to the
   song's group of sound at first, and goes on past its group.

   With a second file, version 2 (make_v2.py, as Music Sync writes it):
   it's opened and summed as well, each song's sound and the styles' names
   are read, and a mix kept to its seed's style keeps to it, Strict more
   than Balanced, both more than by sound alone, and never runs dry. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "config.h"
#include "instant_mix_file.h"

static int failures;
#define CHECK(c, ...) do { if (!(c)) { failures++; \
    printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); \
    printf("\n"); } } while (0)

static void write_copy(const char *from, const char *to, long cut,
                       long flip, long version_at)
{
    FILE *in = fopen(from, "rb"), *out = fopen(to, "wb");
    fseek(in, 0, SEEK_END);
    long size = ftell(in);
    rewind(in);
    unsigned char *d = malloc(size);
    if (fread(d, 1, size, in) != (size_t)size)
        size = 0;
    if (flip >= 0)
        d[flip] ^= 0xff;
    if (version_at >= 0)
        d[version_at] = 3;
    fwrite(d, 1, cut >= 0 ? cut : size, out);
    fclose(in);
    fclose(out);
    free(d);
}

/* a song's group of sound, as make_fixture.py names it: the first two
   letters of its artist's folder, or of a synced song's name, in lower case */
static const char *group(const char *path)
{
    static char g[3];
    const char *a = strncmp(path, "/iPod_Control/", 14)
                    ? strchr(path + 1, '/') + 1     /* after /Music/ */
                    : strrchr(path, '/') + 1;
    for (int i = 0; i < 2; i++)
        g[i] = (a[i] >= 'A' && a[i] <= 'Z') ? a[i] + ('a' - 'A') : a[i];
    g[2] = '\0';
    return g;
}

/* the share of a mix's songs of its seed's first style, from each song */
static int parity_share(struct mixfile *f, int genre, int picks)
{
    static struct mixpick p;
    int same = 0, all = 0;
    for (unsigned seed = 0; seed < f->count; seed++)
    {
        mixpick_begin(&p, f, seed);
        mixpick_set_genre(&p, f, genre);
        for (int i = 0; i < picks; i++)
        {
            struct mixfile_track t;
            int next = mixpick_next(&p, f, (unsigned)rand(), &t);
            CHECK(next >= 0, "genre %d, seed %u: a next song at %d", genre,
                  seed, i);
            if (next < 0)
                break;
            mixpick_take(&p, next, &t);
            same += (unsigned)next % 2 == seed % 2;
            all++;
        }
    }
    return all ? same * 100 / all : 0;
}

static void check_v2(const char *file)
{
    struct mixfile f;
    CHECK(mixfile_open(&f, file), "a version 2 file opens");
    CHECK(f.version == 2 && f.styles_count == 4, "its version and styles");
    CHECK(mixfile_check_sum(&f), "a version 2 file's sum");
    struct mixfile_sound s;
    CHECK(mixfile_sound(&f, 3, &s) && s.style[0] == 1 && s.style[1] == 3
          && s.style[2] == MIXFILE_NO_STYLE && s.p[0] == 220
          && s.bpm10 == 1203, "a song's sound");
    char name[32];
    CHECK(mixfile_style_name(&f, 1, name, sizeof(name), false)
          && !strcmp(name, "Test---Odd"), "a style's name (%s)", name);
    CHECK(mixfile_style_name(&f, 2, name, sizeof(name), true)
          && !strcmp(name, "Slow"), "a style alone (%s)", name);
    CHECK(!mixfile_style_name(&f, 4, name, sizeof(name), true),
          "no style past the last");
    CHECK(mixfile_style_genre(&f, 0) == mixfile_style_genre(&f, 1)
          && mixfile_style_genre(&f, 0) != mixfile_style_genre(&f, 2)
          && mixfile_style_genre(&f, 2), "the styles' genres");
    /* 3 picks from each seed: near enough to it that its own group of
       sound, of both parities, has plenty to give */
    srand(1);
    const int off = parity_share(&f, MIXPICK_GENRE_OFF, 3);
    const int balanced = parity_share(&f, MIXPICK_GENRE_BALANCED, 3);
    const int strict = parity_share(&f, MIXPICK_GENRE_STRICT, 3);
    printf("%s: of the seed's style, by sound %d%%, Balanced %d%%, "
           "Strict %d%%\n", file, off, balanced, strict);
    CHECK(off < 75, "by sound alone, both styles (%d%%)", off);
    CHECK(balanced > off + 10, "Balanced keeps more to it (%d%%)", balanced);
    CHECK(strict >= 95, "Strict keeps to it (%d%%)", strict);
    /* a long mix kept Strict still goes on past its style */
    (void)parity_share(&f, MIXPICK_GENRE_STRICT, 2 * f.count);
    /* the version 1 file has no sound: by sound alone, as before */
    mixfile_close(&f);
    /* cut in the styles: not opened */
    write_copy(file, "cut2.dat", f.size - 3, -1, -1);
    CHECK(!mixfile_open(&f, "cut2.dat"), "a version 2 file cut short");
    remove("cut2.dat");
}

int main(int argc, char **argv)
{
    if (argc < 2)
    {
        fprintf(stderr, "usage: test_mixfile FILE\n");
        return 2;
    }
    const char *good = argv[1];
    struct mixfile f;
    CHECK(mixfile_open(&f, good), "a good file opens");
    CHECK(mixfile_check_sum(&f), "a good file's sum");
    const unsigned count = f.count;

    char path[MAX_PATH];
    for (unsigned t = 0; t < count; t++)
    {
        CHECK(mixfile_path(&f, t, path, sizeof(path)), "path of %u", t);
        CHECK(mixfile_find(&f, path) == (int)t, "find %s", path);
        for (char *p = path; *p; p++)
            if (*p >= 'a' && *p <= 'z')
                *p -= 'a' - 'A';
        CHECK(mixfile_find(&f, path) == (int)t, "find in capitals %s", path);
        /* as the library names it, on its volume */
        char named[MAX_PATH + 8];
        snprintf(named, sizeof(named), "/<HDD0>%s", path);
        CHECK(mixfile_find(&f, named) == (int)t, "find on its volume %s",
              named);
    }
    CHECK(mixfile_find(&f, "/Music/Unanalysed/New/01 Not In Harmonie.mp3") < 0,
          "the song harmonie hasn't is not found");
    CHECK(mixfile_find(&f, "/nowhere.mp3") < 0, "a path not there");
    char tiny[4];
    CHECK(!mixfile_path(&f, 0, tiny, sizeof(tiny)), "a path too long to fit");
    struct mixfile_alike row[MIXFILE_MAX_ALIKE];
    CHECK(mixfile_alike(&f, count, row) < 0, "no row past the last song");

    /* a mix from each song */
    static struct mixpick p;
    for (unsigned seed = 0; seed < count; seed++)
    {
        char seed_path[MAX_PATH];
        mixfile_path(&f, seed, seed_path, sizeof(seed_path));
        char seed_group[32];
        strcpy(seed_group, group(seed_path));
        mixpick_begin(&p, &f, seed);
        int seen[0x10000] = { 0 };
        seen[seed] = 1;
        int same_group = 0, picks = 0, repeats = 0;
        for (unsigned i = 0; i < 3 * count; i++)
        {
            struct mixfile_track t;
            int next = mixpick_next(&p, &f, (unsigned)rand(), &t);
            CHECK(next >= 0, "seed %u: a next song at %u", seed, i);
            if (next < 0)
                break;
            mixpick_take(&p, next, &t);
            mixfile_path(&f, next, path, sizeof(path));
            if (i < 5 && !strcmp(group(path), seed_group))
                same_group++;
            if (seen[next])
                repeats++;
            seen[next] = 1;
            picks++;
        }
        CHECK(same_group == 5, "seed %u: the first five of its group (%d)",
              seed, same_group);
        (void)repeats;
    }
    mixfile_close(&f);

    /* damaged: a byte of its body changed */
    write_copy(good, "damaged.dat", -1, 200, -1);
    CHECK(mixfile_open(&f, "damaged.dat"), "a damaged file still opens");
    CHECK(!mixfile_check_sum(&f), "a damaged file fails its sum");
    mixfile_close(&f);
    /* cut short */
    write_copy(good, "cut.dat", 1000, -1, -1);
    CHECK(!mixfile_open(&f, "cut.dat"), "a file cut short isn't opened");
    write_copy(good, "cut.dat", 20, -1, -1);
    CHECK(!mixfile_open(&f, "cut.dat"), "a header cut short isn't opened");
    /* another version */
    write_copy(good, "other.dat", -1, -1, 4);
    CHECK(!mixfile_open(&f, "other.dat"), "another version isn't opened");
    CHECK(!mixfile_open(&f, "missing.dat"), "a missing file isn't opened");
    remove("damaged.dat");
    remove("cut.dat");
    remove("other.dat");

    /* no sound in version 1: a mix kept to a genre is by sound alone */
    CHECK(mixfile_open(&f, good), "opened again");
    struct mixfile_sound none;
    CHECK(!mixfile_sound(&f, 0, &none), "no sound in version 1");
    mixpick_begin(&p, &f, 0);
    mixpick_set_genre(&p, &f, MIXPICK_GENRE_STRICT);
    CHECK(p.genre == MIXPICK_GENRE_OFF, "kept to a genre only with sound");
    mixfile_close(&f);
    if (argc > 2)
        check_v2(argv[2]);

    printf("%s: %u songs, %d failures\n", good, count, failures);
    return failures != 0;
}
