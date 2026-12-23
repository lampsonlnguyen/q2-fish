#pragma once
typedef unsigned int u32;

/* Full-screen 375x320 image: palette + (count,index) RLE, row-major. */
struct image_asset {
    unsigned short w, h;
    const u32 *pal;
    const unsigned char *rle;
    unsigned rle_len;
};

/* Small sprite, faces left. Index 0 is transparent. */
struct sprite_asset {
    unsigned char w, h;
    const u32 *pal;
    const unsigned char *px;
};

/* One scene per habitat, same order. */
enum habitat { HABITAT_LAKE, HABITAT_RIVER, HABITAT_SEA, HABITAT_POND, HABITAT_SWAMP, HABITAT_COUNT };
/* How deep a fish swims; the hook's depth runs 0 (surface) to 1000 (bottom). */
enum depth_zone { DEPTH_SHALLOW, DEPTH_MID, DEPTH_DEEP, DEPTH_ANY };

enum scene { SCENE_LAKE, SCENE_RIVER, SCENE_SEA, SCENE_POND, SCENE_SWAMP, SCENE_COUNT };
enum behavior { BEHAVE_SMOOTH, BEHAVE_MIXED, BEHAVE_DART, BEHAVE_SINKER, BEHAVE_FLOATER };

struct species_info {
    const char *id, *name, *quip;
    unsigned char habitat, habitat_mask, rarity, weight, shadow, behavior, difficulty;
    unsigned short min_mm, max_mm, value;
    unsigned char bait;          /* bit mask of enum bait the fish bites on */
    unsigned char times, seasons; /* bit masks of enum period and enum season it is about in */
    unsigned char depth;         /* enum depth_zone */
    unsigned char legendary;     /* one of the six: special spawn, shimmer, fanfare */
    unsigned char trash;         /* junk: costs its value, not in the Fishpedia, more common than rare fish */
    const struct sprite_asset *sprite;
    const struct sprite_asset *thumb;  /* at most 28x19, for the Fishpedia grid */
};

extern const struct image_asset title_image;
extern const int title_menu_art;
extern const struct image_asset *const scene_images[];
extern const struct species_info species_table[];
extern const int species_count;
