# organya.h

## Description

organya.h is a simple C89 library for decoding and editing Organya music (.org files).

Organya is a sequenced music format created in 1999 by [Studio Pixel](https://studiopixel.jp/).
It is the predecessor to [PxTone](https://en.wikipedia.org/wiki/PxTone) and was used in games such as
[Cave Story](https://www.cavestory.org/game-info/about-cave-story.php),
[Azarashi (2001 version)](https://www.cavestory.org/pixels-works/azarashi.php),
[STARGAZER](http://www5b.biglobe.ne.jp/~kiss-me/aji/star/), and more.

## Usage

To use this library, just `#include "organya.h"` in your project. Define `ORGANYA_IMPLEMENTATION`
before including the header in one .c file to create the implementation.
You should also link with `-lm` on Linux/BSD systems.

## Example

### Playback

```c
#define ORGANYA_IMPLEMENTATION
#include "organya.h"

int main()
{
    /* Create the context: */
    organya_context ctx;
    if (organya_context_init(&ctx) != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        return -1;
    }
    /* Alternatively, you can use organya_context_init_ex() with flags from
     * organya_compat_flags to sound like a specific player, such as Cave Story. */

    /* Set everything up (these are the default settings): */
    organya_context_set_sample_rate(&ctx, 44100);
    organya_context_set_volume(&ctx, 1);
    organya_context_set_interpolation(&ctx, ORG_INTERPOLATION_CUBIC);
    organya_context_set_output_format(&ctx, ORG_OUTPUT_FORMAT_F32, ORG_FALSE);
    /* Note: Using Cubic interpolation produces output that sounds (almost)
     * identical to original Organya playback (on Windows Vista and later) */

    /* Load a soundbank from a file path: */
    if (organya_context_load_soundbank_file(&ctx, "path/to/file.wdb") != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        organya_context_deinit(&ctx);
        return -1;
    }
    /* Then load a song from a file path: */
    if (organya_context_load_song_file(&ctx, "path/to/file.org") != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        organya_context_deinit(&ctx);
        return -1;
    }
    /* Alternatively, you can load both of these directly from some pointer
     * using organya_context_read_soundbank() and organya_context_read_song().
     * If you have an existing organya_song, you can copy it into the context
     * using organya_context_set_song(). */

    /* Playback is paused at first, so unpause it: */
    organya_context_resume(&ctx);

    /* Generate samples (which would then be output to an audio player, or a
     * .wav file, or etc.). This will output interleaved stereo PCM samples in
     * the format set with organya_context_set_output_format to output_buffer.
     * output_buffer should be at least num_samples * sizeof(output_format) * 2
     * long. */
    organya_context_generate_samples(&ctx, (void *)output_buffer, num_samples);
    /* While the song plays, you can use organya_context_seek(),
     * organya_context_set_mute(), and organya_context_set_fadeout().
     * You can also use organya_context_get_position() and
     * organya_context_get_playback_status() to query playback status, or
     * organya_context_get_song_comments() to read the comments of the song. */

    /* When you're done, deinitialize and free everything. */
    organya_context_deinit(&ctx);
    return 0;
}
```

### Editing

```c
#define ORGANYA_IMPLEMENTATION
#include "organya.h"

int main()
{
    /* Create an empty song: */
    organya_song song;
    if (organya_song_init(&song) != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        return -1;
    }
    /* Alternatively, you can load an existing song using
     * organya_song_load_file() or organya_song_read(). */

    /* Change the song and channel settings: */
    song.tempo_ms = 100;
    song.repeat_start = 0;
    song.repeat_end = 64;
    song.channels[0].instrument = 22;
    song.channels[0].pizzicato = ORG_TRUE;

    /* Add a note to channel 0: */
    organya_event event;
    event.position = 0;
    event.pitch = 48;
    event.length = 4;
    event.volume = ORG_DEFAULT_VOLUME;
    event.pan = ORG_DEFAULT_PAN;
    if (organya_song_set_event(&song, 0, &event) != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        organya_song_deinit(&song);
        return -1;
    }
    /* If an event already exists at event.position, it will be replaced.
     * The length of the note may be truncated if there is another note after
     * it. Adding a note may also truncate the length of a note before it. */

    /* Events can also change only the volume or the pan, without a note: */
    event.position = 2;
    event.pitch = ORG_PROPERTY_NOT_USED;
    event.volume = 120;
    event.pan = ORG_PROPERTY_NOT_USED;
    if (organya_song_set_event(&song, 0, &event) != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        organya_song_deinit(&song);
        return -1;
    }
    /* Note: The maximum number of events a single channel can have is 65535.
     * This is a limitation of the Organya file format.
     * Additionally, most Organya players will either refuse to load, or even
     * crash, if a channel contains more than 4096 events, so keep that in mind. */

    /* Read a channel's events, which are sorted by position: */
    for (i = 0; i < organya_song_get_event_count(&song, 0); ++i)
    {
        organya_song_get_event_at(&song, 0, i, &event);
        /* Do something with the event here */
    }

    /* Remove an event by its position: */
    organya_song_remove_event(&song, 0, 2);

    /* Set the song's comments: */
    organya_song_set_title(&song, "My Song");
    organya_song_set_artist(&song, "Me");
    organya_song_set_version(&song, "organya.h");
    organya_song_set_comments(&song, "This is my Organya song. Created using organya.h's editing API.");

    /* When you're done editing, you can save the song to a file: */
    if (organya_song_save_file(&song, "path/to/file.org", ORG_FALSE) != ORG_RESULT_SUCCESS)
    {
        /* Handle the error here */
        organya_song_deinit(&song);
        return -1;
    }
    /* Alternatively, you can write it to some pointer using
     * organya_song_write(). Use organya_song_get_write_length() to get the
     * file size beforehand. */

    /* To play the song, copy it into a context using
     * organya_context_set_song(). Changing the song afterwards does not change
     * the context's copy. */

    /* When you're done, deinitialize and free everything. */
    organya_song_deinit(&song);
    return 0;
}
```

For more information, see the examples folder in the organya.h repository,
or see the functions defined in organya.h.
