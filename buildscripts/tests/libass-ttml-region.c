#include <ass/ass.h>
#include <stdio.h>
#include <stdlib.h>

static const char header[] =
    "[Script Info]\n"
    "ScriptType: v4.00+\n"
    "PlayResX: 320\n"
    "PlayResY: 180\n"
    "[V4+ Styles]\n"
    "Format: Name, Fontname, Fontsize, PrimaryColour, SecondaryColour, "
    "OutlineColour, BackColour, Bold, Italic, Underline, StrikeOut, ScaleX, "
    "ScaleY, Spacing, Angle, BorderStyle, Outline, Shadow, Alignment, "
    "MarginL, MarginR, MarginV, Encoding\n"
    "Style: Default,sans-serif,18,&H00FFFFFF,&H00FFFFFF,&H00000000,"
    "&H00000000,0,0,0,0,100,100,0,0,1,0,0,2,0,0,0,1\n"
    "[Events]\n"
    "Format: Layer, Start, End, Style, Name, MarginL, MarginR, MarginV, "
    "Effect, Text\n";

struct bounds {
    int x0, x1, y0, y1;
};

static struct bounds find_color(ASS_Image *image, unsigned color)
{
    struct bounds box = {320, 0, 180, 0};
    for (; image; image = image->next) {
        if (image->color != color)
            continue;
        for (int y = 0; y < image->h; y++) {
            for (int x = 0; x < image->w; x++) {
                if (image->bitmap[y * image->stride + x] < 32)
                    continue;
                int sx = image->dst_x + x, sy = image->dst_y + y;
                if (sx < box.x0)
                    box.x0 = sx;
                if (sx + 1 > box.x1)
                    box.x1 = sx + 1;
                if (sy < box.y0)
                    box.y0 = sy;
                if (sy + 1 > box.y1)
                    box.y1 = sy + 1;
            }
        }
    }
    return box;
}

static void push_cue(ASS_Track *track, int order, int start, int duration,
                     int alignment, int y, int clip_top, const char *region,
                     const char *color)
{
    char text[256];
    int size = snprintf(text, sizeof(text),
                        "%d,0,Default,,0,0,0,,%s"
                        "{\\an%d\\pos(160,%d)\\clip(0,%d,320,160)"
                        "\\c&H%s&}Subtitle",
                        order, region, alignment, y, clip_top, color);
    ass_process_chunk(track, text, size, start, duration);
}

static int check_stack(ASS_Library *library, ASS_Renderer *renderer,
                       int alignment, int y)
{
    const unsigned red = 0xff000000, green = 0x00ff0000, blue = 0x0000ff00;
    ASS_Track *track = ass_new_track(library);
    ass_process_codec_private(track, (char *) header, sizeof(header) - 1);
    push_cue(track, 0, 0, 200, alignment, y, 0,
             "{\\ttmlregion(caption,-1,-1)}", "0000FF");
    push_cue(track, 1, 100, 200, alignment, y, 0,
             "{\\ttmlregion(caption,-1,-1)}", "00FF00");
    push_cue(track, 2, 0, 300, alignment, y, 0,
             "{\\ttmlregion(other,-1,-1)}", "FF0000");
    push_cue(track, 3, 0, 300, alignment, y, 0,
             "{\\ttmlregion(caption,-1,10)\\alpha&HFF&}", "FFFFFF");
    ASS_Image *images = ass_render_frame(renderer, track, 50, NULL);
    struct bounds single = find_color(images, red);
    struct bounds other = find_color(images, blue);

    images = ass_render_frame(renderer, track, 150, NULL);
    struct bounds first = find_color(images, red);
    struct bounds second = find_color(images, green);
    struct bounds unaffected = find_color(images, blue);
    struct bounds restored = find_color(ass_render_frame(renderer, track, 250, NULL), green);
    ass_free_track(track);

    int ok = single.y0 < single.y1 && first.y0 < first.y1 &&
             second.y0 < second.y1 && first.y1 <= second.y0 &&
             first.x0 == single.x0 && second.x0 == single.x0 &&
             restored.y0 == single.y0 && restored.y1 == single.y1 &&
             unaffected.y0 == other.y0 && unaffected.y1 == other.y1;
    if (alignment == 2)
        ok &= second.y0 == single.y0;
    if (alignment == 8)
        ok &= first.y0 == single.y0;
    if (!ok)
        fprintf(stderr, "an%d: single %d..%d, overlap %d..%d/%d..%d, restored %d..%d\n",
                alignment, single.y0, single.y1, first.y0, first.y1,
                second.y0, second.y1, restored.y0, restored.y1);
    return ok;
}

static int check_clip(ASS_Library *library, ASS_Renderer *renderer)
{
    ASS_Track *track = ass_new_track(library);
    ass_process_codec_private(track, (char *) header, sizeof(header) - 1);
    push_cue(track, 0, 0, 200, 2, 145, 135,
             "{\\ttmlregion(caption,-1,-1)}", "0000FF");
    push_cue(track, 1, 100, 200, 2, 145, 135,
             "{\\ttmlregion(caption,-1,-1)}", "00FF00");
    struct bounds single = find_color(ass_render_frame(renderer, track, 50, NULL), 0xff000000);
    ASS_Image *images = ass_render_frame(renderer, track, 150, NULL);
    struct bounds first = find_color(images, 0xff000000);
    struct bounds second = find_color(images, 0x00ff0000);
    ass_free_track(track);
    return single.y0 < single.y1 && first.y0 >= first.y1 &&
           second.y0 == single.y0 && second.y1 == single.y1;
}

int main(int argc, char **argv)
{
    if (argc != 2) {
        fprintf(stderr, "usage: %s <font.ttf>\n", argv[0]);
        return EXIT_FAILURE;
    }
    ASS_Library *library = ass_library_init();
    ASS_Renderer *renderer = library ? ass_renderer_init(library) : NULL;
    if (!renderer)
        return EXIT_FAILURE;
    ass_set_frame_size(renderer, 320, 180);
    ass_set_fonts(renderer, argv[1], "sans-serif", ASS_FONTPROVIDER_NONE, NULL, 0);
    int bottom = check_stack(library, renderer, 2, 145);
    int center = check_stack(library, renderer, 5, 90);
    int top = check_stack(library, renderer, 8, 35);
    int clip = check_clip(library, renderer);
    if (!clip)
        fprintf(stderr, "Stacked text escaped its original clip rectangle\n");
    ass_renderer_done(renderer);
    ass_library_done(library);
    return bottom && center && top && clip ? EXIT_SUCCESS : EXIT_FAILURE;
}
