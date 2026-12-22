/*  organya.h v1.06.1
    Author: Strultz

# organya.h

## Description

organya.h is a simple C89 library for decoding and editing Organya music (.org files).

Organya is a sequenced music format created in 1999 by Studio Pixel. It is the predecessor to PxTone
and was used in games such as Cave Story, Azarashi (2001 version), STARGAZER, and more.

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
    // Create the context:
    organya_context ctx;
    if (organya_context_init(&ctx) != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        return -1;
    }
    // Alternatively, you can use organya_context_init_ex() with flags from
    // organya_compat_flags to sound like a specific player, such as Cave Story.

    // Set everything up (these are the default settings):
    organya_context_set_sample_rate(&ctx, 44100);
    organya_context_set_volume(&ctx, 1);
    organya_context_set_interpolation(&ctx, ORG_INTERPOLATION_CUBIC);
    organya_context_set_output_format(&ctx, ORG_OUTPUT_FORMAT_F32, ORG_FALSE);
    // Note: Using Cubic interpolation produces output that sounds (almost)
    // identical to original Organya playback (on Windows Vista and later)

    // Load a soundbank from a file path:
    if (organya_context_load_soundbank_file(&ctx, "path/to/file.wdb") != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        organya_context_deinit(&ctx);
        return -1;
    }
    // Then load a song from a file path:
    if (organya_context_load_song_file(&ctx, "path/to/file.org") != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        organya_context_deinit(&ctx);
        return -1;
    }
    // Alternatively, you can load both of these directly from some pointer
    // using organya_context_read_soundbank() and organya_context_read_song().
    // If you have an existing organya_song, you can copy it into the context
    // using organya_context_set_song().

    // Playback is paused at first, so unpause it:
    organya_context_resume(&ctx);

    // Generate samples (which would then be output to an audio player, or a
    // .wav file, or etc.). This will output interleaved stereo PCM samples in
    // the format set with organya_context_set_output_format to output_buffer.
    // output_buffer should be at least num_samples * sizeof(output_format) * 2
    // long.
    organya_context_generate_samples(&ctx, (void *)output_buffer, num_samples);
    // While the song plays, you can use organya_context_seek(),
    // organya_context_set_mute(), and organya_context_set_fadeout().
    // You can also use organya_context_get_position() and
    // organya_context_get_playback_status() to query playback status, or
    // organya_context_get_song_comments() to read the comments of the song.

    // When you're done, deinitialize and free everything.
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
    // Create an empty song:
    organya_song song;
    if (organya_song_init(&song) != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        return -1;
    }
    // organya_song_init() initializes a blank song by default.
    // You can load an existing song after by using organya_song_load_file()
    // or organya_song_read().

    // Change the song and channel settings:
    song.tempo_ms = 100;
    song.repeat_start = 0;
    song.repeat_end = 64;
    song.channels[0].instrument = 22;
    song.channels[0].pizzicato = ORG_TRUE;

    // Add a note to channel 0:
    organya_event event;
    event.position = 0;
    event.pitch = 48;
    event.length = 4;
    event.volume = ORG_DEFAULT_VOLUME;
    event.pan = ORG_DEFAULT_PAN;
    if (organya_song_set_event(&song, 0, &event) != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        organya_song_deinit(&song);
        return -1;
    }
    // If an event already exists at event.position, it will be replaced.
    // The length of the note may be truncated if there is another note after
    // it. Adding a note may also truncate the length of a note before it.

    // Events can also change only the volume or the pan, without a note:
    event.position = 2;
    event.pitch = ORG_PROPERTY_NOT_USED;
    event.volume = 120;
    event.pan = ORG_PROPERTY_NOT_USED;
    if (organya_song_set_event(&song, 0, &event) != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        organya_song_deinit(&song);
        return -1;
    }
    // Note: The maximum number of events a single channel can have is 65535.
    // This is a limitation of the Organya file format.
    // Additionally, most Organya players will either refuse to load, or even
    // crash, if a channel contains more than 4096 events, so keep that in mind.

    // Read a channel's events, which are sorted by position:
    for (i = 0; i < organya_song_get_event_count(&song, 0); ++i)
    {
        organya_song_get_event_at(&song, 0, i, &event);
        // Do something with the event here
    }

    // Remove an event by its position:
    organya_song_remove_event(&song, 0, 2);

    // Set the song's comments:
    organya_song_set_title(&song, "My Song");
    organya_song_set_artist(&song, "Me");
    organya_song_set_version(&song, "organya.h");
    organya_song_set_comments(&song, "This is my Organya song. Created using organya.h's editing API.");

    // When you're done editing, you can save the song to a file:
    if (organya_song_save_file(&song, "path/to/file.org", ORG_FALSE) != ORG_RESULT_SUCCESS)
    {
        // Handle the error here
        organya_song_deinit(&song);
        return -1;
    }
    // Alternatively, you can write it to some pointer using
    // organya_song_write(). Use organya_song_get_write_length() to get the
    // file size beforehand.

    // To play the song, copy it into a context using
    // organya_context_set_song(). Changing the song afterwards does not change
    // the context's copy.

    // When you're done, deinitialize and free everything.
    organya_song_deinit(&song);
    return 0;
}
```

For more information, see the examples folder in the organya.h repository,
or see the functions defined in this file.

See bottom of file for license information.
*/

#ifndef ORGANYA_H_
#define ORGANYA_H_

#ifdef __cplusplus
extern "C" {
#endif

/* organya.h version */
#define ORGANYA_H_VERSION 10601
#define ORGANYA_H_VERSION_STRING "v1.06.1"

#include <stddef.h>

#ifdef ORG_USE_STDINT
    #include <stdint.h>
    typedef int8_t   org_int8;
    typedef uint8_t  org_uint8;
    typedef int16_t  org_int16;
    typedef uint16_t org_uint16;
    typedef int32_t  org_int32;
    typedef uint32_t org_uint32;
#else
    #include <limits.h>
    #if UCHAR_MAX == 0xFFU
        typedef signed   char  org_int8;
        typedef unsigned char  org_uint8;
    #else
        #error "No 8-bit integer type is available on this platform"
    #endif
    #if USHRT_MAX == 0xFFFFU
        typedef signed   short org_int16;
        typedef unsigned short org_uint16;
    #elif UINT_MAX == 0xFFFFU
        typedef signed   int   org_int16;
        typedef unsigned int   org_uint16;
    #else
        #error "No 16-bit integer type is available on this platform"
    #endif
    #if UINT_MAX == 0xFFFFFFFFUL
        typedef signed   int   org_int32;
        typedef unsigned int   org_uint32;
    #elif ULONG_MAX == 0xFFFFFFFFUL
        typedef signed   long  org_int32;
        typedef unsigned long  org_uint32;
    #elif USHRT_MAX == 0xFFFFFFFFUL
        typedef signed   short org_int32;
        typedef unsigned short org_uint32;
    #else
        #error "No 32-bit integer type is available on this platform"
    #endif
#endif

typedef org_uint8 org_bool;
#define ORG_TRUE 1
#define ORG_FALSE 0

#ifndef ORG_API
    #define ORG_API extern
#endif

#ifndef ORG_PRIVATE
    #define ORG_PRIVATE static
#endif

#define ORG_WAVETABLE_COUNT             100             /* Total number of sounds for melody channels */
#define ORG_PERCUSSION_COUNT            42              /* Total number of sounds for percussion channels */

#define ORG_MELODY_CHANNEL_COUNT        8               /* Number of melody channels */
#define ORG_PERCUSSION_CHANNEL_COUNT    8               /* Number of percussion channels */

#define ORG_CHANNEL_COUNT               (ORG_MELODY_CHANNEL_COUNT + ORG_PERCUSSION_CHANNEL_COUNT)

#define ORG_OCTAVE_COUNT                8

#define ORG_PROPERTY_NOT_USED           0xFF            /* Value for event properties that aren't used */
#define ORG_DEFAULT_VOLUME              200             /* Default volume of notes */
#define ORG_DEFAULT_PAN                 6               /* Default pan of notes */

#define ORG_COMMENT_STRING_LENGTH       0x20

#define ORG_MAX_EVENTS                  65535
#define ORG_MAX_PITCH                   (ORG_OCTAVE_COUNT * 12 - 1)
#define ORG_MAX_NOTE_LENGTH             255
#define ORG_MAX_VOLUME                  254
#define ORG_MAX_PAN                     12

#define ORG_CHUNK_LABEL(a, b, c, d) ((((org_uint32)(d)) << 24) | (((org_uint32)(c)) << 16) | (((org_uint32)(b)) << 8) | ((org_uint32)(a)))

#ifndef ORG_SCRATCH_BUFFER_LENGTH
    #define ORG_SCRATCH_BUFFER_LENGTH   0x200           /* Results in 4 * 2 * 512 = 4 KB */
#endif
#if ORG_SCRATCH_BUFFER_LENGTH <= 0
    #error "ORG_SCRATCH_BUFFER_LENGTH must be greater than 0"
#endif

#define ORG_MIN_SAMPLE_RATE             1000
#define ORG_MAX_SAMPLE_RATE             768000

#define ORG_INVALID_INDEX               ((size_t)-1)

/* --- */

typedef enum organya_result
{
    ORG_RESULT_SUCCESS = 0,     /* Successful */
    ORG_RESULT_ERROR,           /* Generic error status */
    ORG_RESULT_INVALID_ARGS,    /* An argument is invalid or out of range */
    ORG_RESULT_FILE_ERROR,      /* Unable to open file or read malformed data */
    ORG_RESULT_MEMORY_ERROR,    /* Memory allocation failed */
    ORG_RESULT_NOT_FOUND,       /* Nothing found or nothing to act on */
    ORG_RESULT_LIMIT_EXCEEDED   /* List was full or maximum reached */
} organya_result;

/* --- Song Handling --- */

typedef struct organya_event
{
    org_int32 position; /* X position of the event */
    org_uint8 pitch;    /* Pitch of the note (0 to 95 or ORG_PROPERTY_NOT_USED if none) */
    org_uint8 length;   /* Length of the note (1 to 255) */
    org_uint8 volume;   /* Volume of the note (0 to 254 or ORG_PROPERTY_NOT_USED if none) */
    org_uint8 pan;      /* Panning of the note (0 to 12 or ORG_PROPERTY_NOT_USED if none) */
} organya_event;

struct organya_event_list
{
    size_t count;
    size_t capacity;
    organya_event *data;
};

typedef struct organya_channel
{
    org_uint8 instrument; /* Channel instrument index */
    org_uint16 finetune;  /* Channel finetune, only used for melody channels (default is 1000) */
    org_bool pizzicato;   /* Notes will not sustain, only used for melody channels */
    struct organya_event_list events;
} organya_channel;

typedef struct organya_metadata_chunk
{
    org_uint32 label;
    size_t length;
    org_uint8 *data;
} organya_metadata_chunk;

struct organya_metadata
{
    size_t count;
    size_t capacity;
    organya_metadata_chunk *data;
};

typedef struct organya_comments
{
    char title[ORG_COMMENT_STRING_LENGTH + 1];
    char artist[ORG_COMMENT_STRING_LENGTH + 1];
    char version[ORG_COMMENT_STRING_LENGTH + 1];
    char *text;
    org_bool open_comments;
    struct organya_metadata metadata;
} organya_comments;

typedef struct organya_song
{
    org_uint16 tempo_ms;    /* How long one tick takes in milliseconds */
    org_uint8 beats;        /* Number of beats per bar. Does not affect playback */
    org_uint8 steps;        /* Number of steps per beat. Does not affect playback */
    org_int32 repeat_start; /* Repeat range start X position */
    org_int32 repeat_end;   /* Repeat range end X position */
    organya_channel channels[ORG_CHANNEL_COUNT];
    organya_comments comments;
} organya_song;

/**
 * Initializes a default song structure.
 *
 * @param song Pointer to the organya_song structure
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_init(organya_song *song);

/**
 * Frees any existing event data.
 *
 * @param song Pointer to the organya_song structure
**/
ORG_API void organya_song_deinit(organya_song *song);

/**
 * Frees any existing event data and sets properties to their defaults.
 *
 * @param song Pointer to the organya_song structure
**/
ORG_API void organya_song_clean(organya_song *song);

/**
 * Copies song data from src to dst. This is a deep copy, meaning all event data is reallocated.
 * This function initializes dst, so do not initialize it yourself first.
 *
 * @param dst Pointer of the destination
 * @param src Pointer of the source to copy
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_copy(organya_song *dst, const organya_song *src);

/**
 * Reads Organya data.
 * The song must be initialized with organya_song_init() first.
 *
 * This function does not validate any values. Song properties and events can include out-of-range values or unordered event lists.
 * The API will handle these values gracefully, but if you'd like to correct them, use organya_song_repair().
 *
 * @param song Pointer to the organya_song structure
 * @param song_data Song data bytes - this would be the contents of an org file
 * @param data_length Length of song_data
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see organya_song_needs_repair
 * @see organya_song_repair
**/
ORG_API organya_result organya_song_read(organya_song *song, const org_uint8 *song_data, size_t data_length);

/**
 * Get the number of bytes required to save this song to a file.
 *
 * @param song Pointer to the organya_song structure
 * @param no_comments If true, comments and metadata will be omitted from the file
 *
 * @returns Byte count, or 0 on error
**/
ORG_API size_t organya_song_get_write_length(const organya_song *song, org_bool no_comments);

/**
 * Writes Organya data out to song_data.
 * It is recommended to use organya_song_get_write_length beforehand to calculate data_length.
 *
 * @param song Pointer to the organya_song structure
 * @param song_data Output buffer where the data will be written to
 * @param data_length Length in bytes of the song_data buffer
 * @param no_comments If true, comments and metadata will be omitted from the file
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see organya_song_get_write_length
**/
ORG_API organya_result organya_song_write(const organya_song *song, org_uint8 *song_data, size_t data_length, org_bool no_comments);

#ifndef ORG_NO_STDIO

/**
 * Loads and reads Organya data from a file.
 * The song must be initialized with organya_song_init() first.
 *
 * @param song Pointer to the organya_song structure
 * @param file_path Path of file to load
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_load_file(organya_song *song, const char *file_path);

/**
 * Writes Organya data to a file.
 *
 * @param song Pointer to the organya_song structure
 * @param file_path Path of file to save
 * @param no_comments If true, comments and metadata will be omitted from the file
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_save_file(const organya_song *song, const char *file_path, org_bool no_comments);

#endif

/**
 * Gets the number of events within a channel.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 *
 * @returns Event count
**/
ORG_API size_t organya_song_get_event_count(const organya_song *song, size_t channel);

/**
 * Gets the data of an event by its position.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 * @param out_event Output parameter returning the event data. NULL to ignore
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_get_event(const organya_song *song, size_t channel, org_int32 position, organya_event *out_event);

/**
 * Gets the index of the event at position.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 *
 * @returns The index of the event, or ORG_INVALID_INDEX if there is none
**/
ORG_API size_t organya_song_get_event_index(const organya_song *song, size_t channel, org_int32 position);

/**
 * Finds the last event at or before position and returns its index.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 *
 * @returns The index of the found event, or ORG_INVALID_INDEX if none were found
**/
ORG_API size_t organya_song_find_event_before(const organya_song *song, size_t channel, org_int32 position);

/**
 * Finds the first event at or after position and returns its index.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 *
 * @returns The index of the found event, or ORG_INVALID_INDEX if none were found
**/
ORG_API size_t organya_song_find_event_after(const organya_song *song, size_t channel, org_int32 position);

/**
 * Finds the index of a note that covers position.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 *
 * @returns The index of the found event, or ORG_INVALID_INDEX if none were found
**/
ORG_API size_t organya_song_find_note(const organya_song *song, size_t channel, org_int32 position);

/**
 * Gets the data of an event by its index.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param index Target event index
 * @param out_event Output parameter returning the event data. NULL to ignore
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_get_event_at(const organya_song *song, size_t channel, size_t index, organya_event *out_event);

/**
 * Sets the data of an event, or inserts a new event if there isn't one at event->position.
 * If the new event is a note, any note before it with an overlapping length will be truncated.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param event Event data to set
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_event(organya_song *song, size_t channel, const organya_event *event);

/**
 * Removes an event, if it exists.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Target event position
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_remove_event(organya_song *song, size_t channel, org_int32 position);

/**
 * Removes all events within a range.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_clear_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length);

/**
 * Inserts an empty range.
 * If any events exist within or beyond this range, they will be moved length steps forward.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_insert_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length);

/**
 * Removes a range of events and moves any events beyond it backward.
 * If a note before the range ends up overlapping with a moved note, it will be truncated.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_delete_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length);

/**
 * Transposes all notes within a range.
 * Out of range values as a result of this operation will be clamped.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 * @param amount Relative amount to transpose by (-95 to 95)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_transpose_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount);

/**
 * Amplifies all notes within a range.
 * Out of range values as a result of this operation will be clamped.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 * @param amount Relative amount to amplify by (-254 to 254)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_amplify_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount);

/**
 * Pans all notes within a range.
 * Out of range values as a result of this operation will be clamped.
 *
 * @param song Pointer to the organya_song structure
 * @param channel Target channel index
 * @param position Range position
 * @param length Range length
 * @param amount Relative amount to pan by (-12 to 12)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_pan_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount);

/**
 * Swaps the instrument and event data of two channels.
 * If the 2 channels are different types, the instrument data is ignored.
 *
 * @param song Pointer to the organya_song structure
 * @param channel_a First channel index
 * @param channel_b Second channel index
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_swap_channels(organya_song *song, size_t channel_a, size_t channel_b);

/**
 * Copies the settings of another song into this one.
 * This does not copy metadata or event data.
 *
 * @param dst Pointer to the organya_song structure
 * @param src Pointer to the song to copy the settings from
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_settings(organya_song *dst, const organya_song *src);

/**
 * Checks if any values in this song are invalid or out of range.
 * This follows the same checks as organya_song_repair(), so you can use this to check if anything will be changed first.
 * This does not always mean the song won't load or play back correctly.
 *
 * @param song Pointer to the organya_song structure
 *
 * @returns True if the file contains invalid data, false otherwise
**/
ORG_API org_bool organya_song_needs_repair(const organya_song *song);

/**
 * Repairs a song, fixing any invalid data it may contain.
 * This will return ORG_RESULT_NOT_FOUND if the song was not modified.
 *
 * @param song Pointer to the organya_song structure
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_repair(organya_song *song);

/**
 * Gets the number of metadata chunks in this file.
 *
 * @param song Pointer to the organya_song structure
 *
 * @returns Chunk count
**/
ORG_API size_t organya_song_get_metadata_chunk_count(const organya_song *song);

/**
 * Gets a metadata chunk by its label.
 *
 * @param song Pointer to the organya_song structure
 * @param label Chunk label (use the ORG_CHUNK_LABEL macro)
 * @param out_chunk Output parameter returning the info of the chunk. NULL to ignore
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_get_metadata_chunk(const organya_song *song, org_uint32 label, organya_metadata_chunk *out_chunk);

/**
 * Gets a metadata chunk by its index.
 *
 * @param song Pointer to the organya_song structure
 * @param index Chunk index
 * @param out_chunk Output parameter returning the info of the chunk. NULL to ignore
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_get_metadata_chunk_at(const organya_song *song, size_t index, organya_metadata_chunk *out_chunk);

/**
 * Creates, resizes, or removes a metadata chunk.
 * If the chunk already exists and the length is the same, this acts as a get.
 * If the length differs, the data will be retained. New bytes will be initialized to 0.
 * If the length is 0, the chunk will be removed.
 *
 * @param song Pointer to the organya_song structure
 * @param chunk Contains the info of the chunk to set. The .data field will be updated if this function succeeds.
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_metadata_chunk(organya_song *song, organya_metadata_chunk *chunk);

/**
 * Sets the title of the song.
 *
 * @param song Pointer to the organya_song structure
 * @param title Song title string, up to 32 characters (more will be truncated)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_title(organya_song *song, const char *title);

/**
 * Sets the artist of the song.
 *
 * @param song Pointer to the organya_song structure
 * @param artist Artist name string, up to 32 characters (more will be truncated)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_artist(organya_song *song, const char *artist);

/**
 * Sets the software version of the song.
 *
 * @param song Pointer to the organya_song structure
 * @param version Software version string, up to 32 characters (more will be truncated)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_version(organya_song *song, const char *version);

/**
 * Sets the comments of the song.
 *
 * @param song Pointer to the organya_song structure
 * @param text Comments string
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_song_set_comments(organya_song *song, const char *text);

/* --- Context Handling --- */

#define ORG_MIN(a, b)   ((a) < (b) ? (a) : (b))
#define ORG_MAX(a, b)   ((a) > (b) ? (a) : (b))
#define ORG_ABS(a)      ((a) > 0 ? (a) : -(a))

#ifndef ORG_LANCZOS_WINDOW
    #define ORG_LANCZOS_WINDOW 3
#endif

#define ORG_MAX_MARGIN  ORG_MAX(ORG_LANCZOS_WINDOW, 2)
#define ORG_MAX_TAPS    (ORG_MAX_MARGIN * 2)

/* Cubic interpolation is the default setting for accuracy's sake. */
typedef enum organya_interpolation
{
    ORG_INTERPOLATION_NONE = 0, /* Zero order hold (1 point) (not recommended) */
    ORG_INTERPOLATION_LINEAR,   /* Linear interpolation (2 point) */
    ORG_INTERPOLATION_CUBIC,    /* Lagrange interpolation (4 point) */
    ORG_INTERPOLATION_SINC      /* Lanczos interpolation (6 point) */
} organya_interpolation;

typedef enum organya_output_format
{
    ORG_OUTPUT_FORMAT_F32 = 0, /* 32 bit floating point */
    ORG_OUTPUT_FORMAT_S32,     /* 32 bit signed integer */
    ORG_OUTPUT_FORMAT_S16,     /* 16 bit signed integer */
    ORG_OUTPUT_FORMAT_U8       /* 8 bit unsigned integer */
} organya_output_format;

/* Compatibility with specific Organya players, such as old OrgMaker versions, Cave Story, etc. */
enum organya_compat_flags
{
    ORG_COMPAT_LEGACY_VOLUME        = 1 << 0,   /* From OrgMaker only: Volume was calculated differently and was much louder. */
    ORG_COMPAT_2_X_TUNING           = 1 << 1,   /* From OrgMaker 2.x: Note tuning calculation differed. This can alter phasing. */
    ORG_COMPAT_1_0_NOTE_CHANGE      = 1 << 2,   /* From OrgMaker 1.0, 1.1: Note changes had different logic. */
    ORG_COMPAT_1_0_VOLUME_BUG       = 1 << 3,   /* From OrgMaker 1.0, 1.1: Volume events while no note was playing could affect the volume of other channels. */
    ORG_COMPAT_CS_PIZZICATO_BUG     = 1 << 4,   /* From Cave Story: Pizzicato functionality was broken, causing the extended samples to loop. */
    ORG_COMPAT_CS_VOLUME_BUG        = 1 << 5,   /* From Cave Story, OrgView: Volume events would not work if they were the last event in the channel. */
    ORG_COMPAT_CS_PERCUSSION        = 1 << 6,   /* From Cave Story: The percussion instruments were hard-coded. */
    ORG_COMPAT_NO_VOLUME_RAMP       = 1 << 7,   /* Disable volume ramping, resulting in a click when volumes are changed. */
    ORG_COMPAT_LEGACY_PAUSING       = 1 << 8,   /* Use old method for pausing and resuming music. */
    ORG_COMPAT_EXACT_TIMING         = 1 << 9,   /* Disable DirectSound 10ms timing quantization. */
    ORG_COMPAT_NO_SOUND_LOOP_BUG    = 1 << 10,  /* Disable DirectSound bug where setting a sound's looping to false does not work in specific cases. */
    ORG_COMPAT_1_X_TUNING           = 1 << 11   /* From OrgMaker 1.x: Note tuning calculation differed. This can alter phasing. */
};

/* Compatibility presets for specific players. Note that some of these require different soundbanks to sound correct. */
#define ORG_COMPAT_DEFAULT (0)
#define ORG_COMPAT_CAVE_STORY (ORG_COMPAT_CS_PIZZICATO_BUG | ORG_COMPAT_CS_VOLUME_BUG | ORG_COMPAT_CS_PERCUSSION | ORG_COMPAT_LEGACY_PAUSING)
#define ORG_COMPAT_ORGMAKER_1_0 (ORG_COMPAT_LEGACY_VOLUME | ORG_COMPAT_1_0_NOTE_CHANGE | ORG_COMPAT_1_0_VOLUME_BUG | ORG_COMPAT_LEGACY_PAUSING | ORG_COMPAT_1_X_TUNING)
#define ORG_COMPAT_ORGMAKER_1_3 (ORG_COMPAT_LEGACY_VOLUME | ORG_COMPAT_LEGACY_PAUSING | ORG_COMPAT_1_X_TUNING)
#define ORG_COMPAT_ORGMAKER_2_0 (ORG_COMPAT_LEGACY_VOLUME | ORG_COMPAT_2_X_TUNING)
#define ORG_COMPAT_ORGMAKER_3_0 (ORG_COMPAT_EXACT_TIMING | ORG_COMPAT_NO_SOUND_LOOP_BUG)
#define ORG_COMPAT_ORGMAKER_3_1 (0)

/* Internal sample data. Not intended to be used directly */
struct organya_internal_sound
{
    size_t sample_count;
    org_int8 *data;
    org_uint32 position;
    float samples[ORG_MAX_TAPS];
    org_uint32 ring;
    float sub_position;
    org_uint32 frequency;
    float position_increment;
    org_uint8 silence_timer;
    org_bool playing;
    org_bool play_started;
    org_bool looping;
    float volume;
    float pan_left;
    float pan_right;
    float volume_left;
    float volume_right;
    float target_volume_left;
    float target_volume_right;
    org_uint32 volume_ticks;
    org_uint32 total_samples;
    struct organya_context *context;
};

typedef struct organya_playback_status
{
    org_uint8 pitch;                     /* Current pitch, or ORG_PROPERTY_NOT_USED if nothing is playing */
    org_uint8 volume;                    /* Current volume */
    org_uint8 pan;                       /* Current pan */
} organya_playback_status;

/* Channel playback data */
struct organya_melody
{
    organya_playback_status status;

    size_t index;                        /* Next note index */
    org_uint32 ticks;                    /* Ticks left for current note */
    org_uint8 alt;                       /* Alternate key index */
    org_bool muted;                      /* Channel mute */

    struct organya_internal_sound sounds[ORG_OCTAVE_COUNT][2]; /* Internal sounds */
};

struct organya_percussion
{
    organya_playback_status status;

    size_t index;                 /* Next note index */
    org_bool muted;               /* Channel mute */

    struct organya_internal_sound sound; /* Internal sound */
};

/* The main context */
typedef struct organya_context
{
    /* Song playback data */
    organya_song song;
    org_int32 position;
    org_int32 last_position;
    org_uint32 samples_to_next_tick;
    org_uint32 tick_remainder;
    org_uint32 ms_passed;
    org_uint32 volume_ramp;

    struct organya_melody melody_index[ORG_MELODY_CHANNEL_COUNT];
    struct organya_percussion percussion_index[ORG_PERCUSSION_CHANNEL_COUNT];

    /* User settings */
    float volume;
    org_uint32 sample_rate;
    organya_interpolation interpolation;
    double sinc_window_cos[2 * ORG_LANCZOS_WINDOW];
    double sinc_window_sin[2 * ORG_LANCZOS_WINDOW];
    float scratch_buffer[ORG_SCRATCH_BUFFER_LENGTH * 2];
    org_bool mono_output;
    organya_output_format output_format;
    org_bool paused;
    org_bool dither_output;
    org_uint32 dither_rng;
    org_uint32 compat_flags;
    org_int16 org_volume;
    org_bool org_fadeout;

    /* For soundbanks */
    org_bool has_sounds;
    org_uint8 melody_wave_data[ORG_WAVETABLE_COUNT * 0x100];
    struct
    {
        org_uint32 length;
        org_uint8 *data;
    } percussion_wave_data[ORG_PERCUSSION_COUNT];
} organya_context;

/**
 * Initializes an Organya context.
 *
 * @param context Pointer to the organya_context structure
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see organya_context_init_ex
**/
ORG_API organya_result organya_context_init(organya_context *context);

/**
 * Initializes an Organya context.
 *
 * @param context Pointer to the organya_context structure
 * @param flags Compatibility flags, ORed together
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see enum organya_compat_flags
**/
ORG_API organya_result organya_context_init_ex(organya_context *context, org_uint32 flags);

/**
 * Deinitializes an Organya context.
 *
 * @param context Pointer to the organya_context structure
**/
ORG_API void organya_context_deinit(organya_context *context);

/**
 * Reads soundbank data.
 *
 * @param context Pointer to the organya_context structure
 * @param bank_data Soundbank data bytes - this would be the contents of a wdb file
 * @param data_length Length of bank_data
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_read_soundbank(organya_context *context, const org_uint8 *bank_data, size_t data_length);

#ifndef ORG_NO_STDIO

/**
 * Loads and reads soundbank data from a file.
 *
 * @param context Pointer to the organya_context structure
 * @param file_path Path of .wdb file to load
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_load_soundbank_file(organya_context *context, const char *file_path);

#endif

/**
 * Sets the playback sample rate.
 *
 * @param context Pointer to the organya_context structure
 * @param sample_rate Samples per second (ORG_MIN_SAMPLE_RATE to ORG_MAX_SAMPLE_RATE)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_set_sample_rate(organya_context *context, org_uint32 sample_rate);

/**
 * Sets the playback volume.
 *
 * @param context Pointer to the organya_context structure
 * @param volume Playback volume (1 is full volume)
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_set_volume(organya_context *context, float volume);

/**
 * Sets the interpolation mode. Affects quality of pitch changes.
 *
 * @param context Pointer to the organya_context structure
 * @param interpolation Interpolation mode to use
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see organya_interpolation
**/
ORG_API organya_result organya_context_set_interpolation(organya_context *context, organya_interpolation interpolation);

/**
 * Sets the format to output samples in.
 *
 * @param context Pointer to the organya_context structure
 * @param output_format Output format to use
 * @param dither_output Enable dithering for integer formats
 *
 * @returns Success/failure status; see organya_result enum for possible values
 *
 * @see organya_output_format
**/
ORG_API organya_result organya_context_set_output_format(organya_context *context, organya_output_format output_format, org_bool dither_output);

/**
 * Sets whether the output buffer should be mono.
 *
 * @param context Pointer to the organya_context structure
 * @param mono_output True if mono, false otherwise
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_set_mono_output(organya_context *context, org_bool mono_output);

/**
 * Sets the song data this structure should play back.
 *
 * @param context Pointer to the organya_context structure
 * @param song Pointer to the organya_song structure. This will be deep-copied, so modifying it after will not affect the context.
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_set_song(organya_context *context, const organya_song *song);

/**
 * Reads Organya data.
 *
 * @param context Pointer to the organya_context structure
 * @param song_data Song data bytes - this would be the contents of an org file
 * @param data_length Length of song_data
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_read_song(organya_context *context, const org_uint8 *song_data, size_t data_length);

#ifndef ORG_NO_STDIO

/**
 * Loads and reads Organya data from a file.
 *
 * @param context Pointer to the organya_context structure
 * @param file_path Path of file to load
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_load_song_file(organya_context *context, const char *file_path);

#endif

/**
 * Unloads the currently loaded song.
 *
 * @param context Pointer to the organya_context structure
**/
ORG_API void organya_context_unload_song(organya_context *context);

/**
 * Gets the currently loaded song.
 *
 * @param context Pointer to the organya_context structure
 *
 * @returns Song
**/
ORG_API const organya_song *organya_context_get_song(organya_context *context);

/**
 * Gets the comments of the currently loaded song.
 *
 * @param context Pointer to the organya_context structure
 *
 * @returns Song comments
**/
ORG_API const organya_comments *organya_context_get_song_comments(organya_context *context);

/**
 * Gets if a channel is currently muted
 *
 * @param context Pointer to the organya_context structure
 * @param channel Index of channel to check
 *
 * @returns True if the channel is muted, false otherwise
**/
ORG_API org_bool organya_context_is_muted(organya_context *context, size_t channel);

/**
 * Gets the current play position.
 * The output parameters may be NULL if you do not want to receive them.
 *
 * @param context Pointer to the organya_context structure
 * @param out_display_position Output parameter that returns the visual playback position; intended for displaying
 * @param out_actual_position Output parameter that returns the actual current playback position
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_get_position(organya_context *context, org_int32 *out_display_position, org_int32 *out_actual_position);

/**
 * Gets the length in samples of the currently loaded song.
 *
 * @param context Pointer to the organya_context structure
 * @param plays Number of times to play the song. 0 will only include the intro
 *
 * @returns Sample count, or 0 on error
**/
ORG_API org_uint32 organya_context_get_playback_length(organya_context *context, org_uint32 plays);

/**
 * Gets the current playback status of a channel.
 * This will return ORG_RESULT_NOT_FOUND if no note is playing.
 *
 * @param context Pointer to the organya_context structure
 * @param channel Index of channel to get
 * @param out_status Output parameter that returns the channel's playback status
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_get_playback_status(organya_context *context, size_t channel, organya_playback_status *out_status);

/**
 * Sets the current song position.
 *
 * @param context Pointer to the organya_context structure
 * @param position Position to seek to
**/
ORG_API void organya_context_seek(organya_context *context, org_int32 position);

/**
 * Sets if a channel is muted.
 *
 * @param context Pointer to the organya_context structure
 * @param channel Index of channel to mute
 * @param mute If the channel should be muted
**/
ORG_API void organya_context_set_mute(organya_context *context, size_t channel, org_bool mute);

/**
 * Toggles Organya fadeout, which will decrease the song's volume over time.
 * This setting will reset when a new song is loaded.
 *
 * @param context Pointer to the organya_context structure
 * @param fadeout If fadeout should be enabled or disabled
**/
ORG_API void organya_context_set_fadeout(organya_context *context, org_bool fadeout);

/**
 * Pauses the active song playback.
 *
 * @param context Pointer to the organya_context structure
**/
ORG_API void organya_context_pause(organya_context *context);

/**
 * Resumes the active song playback.
 *
 * @param context Pointer to the organya_context structure
**/
ORG_API void organya_context_resume(organya_context *context);

/**
 * Starts testing a single note.
 * Requires that the context is currently paused.
 *
 * @param context Pointer to the organya_context structure
 * @param channel Channel for the note to play on
 * @param pitch Pitch of the note to play
 * @param volume Volume of the note to play
 * @param pan Panning of the note to play
**/
ORG_API void organya_context_start_note(organya_context *context, size_t channel, org_uint8 pitch, org_uint8 volume, org_uint8 pan);

/**
 * Stops testing a single note.
 * Requires that the context is currently paused.
 *
 * @param context Pointer to the organya_context structure
 * @param channel Channel of the note to stop
**/
ORG_API void organya_context_stop_note(organya_context *context, size_t channel);

/**
 * Copies the settings of a song into the context. This does not copy metadata or event data.
 *
 * @param context Pointer to the organya_context structure
 * @param song Pointer to the song to copy the settings from
 *
 * @returns Success/failure status; see organya_result enum for possible values
**/
ORG_API organya_result organya_context_set_song_settings(organya_context *context, const organya_song *song);

/**
 * Ticks the internal Organya player.
 *
 * @param context Pointer to the organya_context structure
**/
ORG_API void organya_context_tick(organya_context *context);

/**
 * Renders samples of Organya playback.
 * This function will write samples to output in the format specified by organya_context_set_output_format.
 * If the context is set to output in stereo, the samples will be interleaved.
 *
 * @param context Pointer to the organya_context structure
 * @param output Buffer, with sample_count * 2 elements
 * @param sample_count Number of samples to generate
 *
 * @returns Number of samples generated
**/
ORG_API size_t organya_context_generate_samples(organya_context *context, void *output, size_t sample_count);

#ifdef __cplusplus
}
#endif

#endif /* ORGANYA_H_ */

/* Implementation */
#ifdef ORGANYA_IMPLEMENTATION

#include <stdlib.h>
#include <string.h>
#include <math.h>

#ifndef ORG_NO_STDIO
#include <stdio.h>
#endif

#ifndef ORG_MALLOC
    #define ORG_MALLOC(s) malloc(s)
#endif
#ifndef ORG_REALLOC
    #define ORG_REALLOC(p, s) realloc(p, s)
#endif
#ifndef ORG_FREE
    #define ORG_FREE(p) free(p)
#endif

#define ORG_PI 3.14159265358979323846

#define ORG_CLAMP(a, n, x) ((a) > (x) ? (x) : ((a) < (n) ? (n) : (a)))
#define ORG_MOD_CLAMP(a, x, y) ((a) >= (x) ? (a) - (x) : ((a) < (y) ? ((a) - (y)) + (x) : (a)))

#define ORG_READ_8_LE(p)    ((org_uint8)((p)[0]))
#define ORG_READ_16_LE(p)   ((org_uint16)(((org_uint32)(p)[1] << 8) | ((p)[0])))
#define ORG_READ_32_LE(p)   ((org_uint32)(((org_uint32)(p)[3] << 24) | ((org_uint32)(p)[2] << 16) | ((org_uint32)(p)[1] << 8) | ((p)[0])))

#define ORG_WRITE_8_LE(p, v) ((p)[0] = (v))
#define ORG_WRITE_16_LE(p, v) ((p)[0] = ((v) & 0xFF), (p)[1] = (((v) >> 8) & 0xFF))
#define ORG_WRITE_32_LE(p, v) ((p)[0] = ((v) & 0xFF), (p)[1] = (((v) >> 8) & 0xFF), (p)[2] = (((v) >> 16) & 0xFF), (p)[3] = (((v) >> 24) & 0xFF))

#define ORG_MIN_SONG_SIZE       (6 + 12 + (ORG_CHANNEL_COUNT * 6))
#define ORG_MIN_SOUNDBANK_SIZE  ((ORG_WAVETABLE_COUNT * 0x100) + (ORG_PERCUSSION_COUNT * 4))

#ifdef __GNUC__
    #define ORG_HOT __attribute__((hot))
#else
    #define ORG_HOT
#endif

ORG_PRIVATE size_t organya_internal_next_pow_2(size_t n)
{
    if (n <= 1)
    {
        return 1;
    }

    --n;
    n |= n >> 1;
    n |= n >> 2;
    n |= n >> 4;
    n |= n >> 8;
    n |= n >> 16;
    n |= (n >> 16) >> 16;

    return n + 1;
}

/* --- Playback Handling --- */

ORG_PRIVATE organya_result organya_internal_sound_init(struct organya_internal_sound *sound, organya_context *context, size_t sample_count);
ORG_PRIVATE void organya_internal_sound_deinit(struct organya_internal_sound *sound);
ORG_PRIVATE void organya_internal_sound_set_frequency(struct organya_internal_sound *sound, org_uint32 freq);
ORG_PRIVATE void organya_internal_sound_set_volume(struct organya_internal_sound *sound, org_int16 volume_db);
ORG_PRIVATE void organya_internal_sound_set_pan(struct organya_internal_sound *sound, org_int16 pan_db);
ORG_PRIVATE void organya_internal_sound_play(struct organya_internal_sound *sound, org_bool loop);
ORG_PRIVATE void organya_internal_sound_stop(struct organya_internal_sound *sound);
ORG_PRIVATE void organya_internal_sound_generate_samples(struct organya_internal_sound *sound, float *output, size_t samples);

/* --- Context Handling --- */

/* Constant tables */
static const org_int16 organya_wave_size_table[ORG_OCTAVE_COUNT] = {256, 256, 128, 128, 64, 32, 16, 8};

static const org_int16 organya_frequency_table[12] = {262, 277, 294, 311, 330, 349, 370, 392, 415, 440, 466, 494};

/* Alternate tables used in different versions */
static const org_int16 organya_frequency_table_alt_1[12] = {261, 278, 294, 311, 329, 349, 371, 391, 414, 440, 466, 494};
static const double organya_frequency_table_alt_2[12] = {
        261.6255653006,  277.18263097687, 293.66476791741, 311.12698372208,
        329.62755691287, 349.228231433,   369.99442271163, 391.99543598175,
        415.30469757995, 440,             466.16376151809, 493.88330125612
};

static const org_int16 organya_panning_table[13] = {0, 43, 86, 129, 172, 215, 256, 297, 340, 383, 426, 469, 512};

static const org_uint8 organya_default_percussion[ORG_PERCUSSION_CHANNEL_COUNT] = {0, 2, 5, 6, 4, 8};

/* organya_song */

ORG_PRIVATE org_uint16 organya_internal_song_get_file_version(const organya_song *song)
{
    size_t i;
    org_uint16 version = 1;

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (song->channels[i].pizzicato)
        {
            version = 2;
        }
    }

    for (i = ORG_MELODY_CHANNEL_COUNT; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (song->channels[i].instrument >= 12)
        {
            version = 3;
        }
    }

    return version;
}

ORG_PRIVATE size_t organya_internal_song_get_event_index(const organya_song *song, size_t channel, org_int32 position, org_int32 mode)
{
    size_t low = 0;
    size_t high = song->channels[channel].events.count;
    size_t mid;

    if (song->channels[channel].events.data == NULL)
    {
        return ORG_INVALID_INDEX;
    }

    while (low < high)
    {
        mid = low + (high - low) / 2;

        if (song->channels[channel].events.data[mid].position < position)
        {
            low = mid + 1;
        }
        else if (song->channels[channel].events.data[mid].position > position)
        {
            high = mid;
        }
        else
        {
            return mid;
        }
    }

    if (mode == 1 && low > 0)
    {
        return low - 1;
    }
    else if (mode == 2 && high < song->channels[channel].events.count)
    {
        return high;
    }

    return ORG_INVALID_INDEX;
}

/* API functions */

ORG_API organya_result organya_song_init(organya_song *song)
{
    size_t i;

    if (song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* song_clean tries to free event_list, so make sure it's NULL */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        song->channels[i].events.data = NULL;
    }

    /* It tries to free the comments text and metadata too */
    song->comments.text = NULL;
    song->comments.metadata.data = NULL;

    /* Initialize song data */
    organya_song_clean(song);

    return ORG_RESULT_SUCCESS;
}

ORG_API void organya_song_deinit(organya_song *song)
{
    size_t i;

    if (song == NULL)
    {
        return;
    }

    /* Free channels */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (song->channels[i].events.data != NULL)
        {
            ORG_FREE(song->channels[i].events.data);
            song->channels[i].events.data = NULL;
        }
    }

    /* Free comments text */
    if (song->comments.text != NULL)
    {
        ORG_FREE(song->comments.text);
        song->comments.text = NULL;
    }

    /* Free metadata chunks */
    if (song->comments.metadata.data != NULL)
    {
        for (i = 0; i < song->comments.metadata.count; ++i)
        {
            if (song->comments.metadata.data[i].data != NULL)
            {
                ORG_FREE(song->comments.metadata.data[i].data);
            }
        }

        ORG_FREE(song->comments.metadata.data);
        song->comments.metadata.data = NULL;
    }
}

ORG_API void organya_song_clean(organya_song *song)
{
    size_t i;

    if (song == NULL)
    {
        return;
    }

    /* These are the default song properties in OrgMaker 3.1.0 */
    song->tempo_ms = 125; /* 125 ms = 120 bpm (with the default settings) */
    song->beats = 4;
    song->steps = 4;
    song->repeat_start = 0;
    song->repeat_end = 100 * (song->beats * song->steps);

    /* Reset melody channel */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        song->channels[i].instrument = (org_uint8)(i * 11);
        song->channels[i].finetune = 1000;
        song->channels[i].pizzicato = ORG_FALSE;

        song->channels[i].events.count = 0;
        song->channels[i].events.capacity = 0;
        if (song->channels[i].events.data != NULL)
        {
            ORG_FREE(song->channels[i].events.data);
            song->channels[i].events.data = NULL;
        }
    }

    /* Reset percussion channel */
    for (i = ORG_MELODY_CHANNEL_COUNT; i < ORG_CHANNEL_COUNT; ++i)
    {
        song->channels[i].instrument = organya_default_percussion[i - ORG_MELODY_CHANNEL_COUNT];
        song->channels[i].finetune = 1000;
        song->channels[i].pizzicato = ORG_FALSE;

        song->channels[i].events.count = 0;
        song->channels[i].events.capacity = 0;
        if (song->channels[i].events.data != NULL)
        {
            ORG_FREE(song->channels[i].events.data);
            song->channels[i].events.data = NULL;
        }
    }

    /* Clear comments */
    memset(song->comments.title, '\0', ORG_COMMENT_STRING_LENGTH + 1);
    memset(song->comments.artist, '\0', ORG_COMMENT_STRING_LENGTH + 1);
    memset(song->comments.version, '\0', ORG_COMMENT_STRING_LENGTH + 1);

    if (song->comments.text != NULL)
    {
        ORG_FREE(song->comments.text);
        song->comments.text = NULL;
    }
    song->comments.open_comments = ORG_FALSE;

    if (song->comments.metadata.data != NULL)
    {
        for (i = 0; i < song->comments.metadata.count; ++i)
        {
            ORG_FREE(song->comments.metadata.data[i].data);
        }

        ORG_FREE(song->comments.metadata.data);
        song->comments.metadata.data = NULL;
    }

    song->comments.metadata.count = 0;
    song->comments.metadata.capacity = 0;
}

ORG_API organya_result organya_song_copy(organya_song *dst, const organya_song *src)
{
    size_t i;
    organya_song temp;

    if (dst == NULL || src == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    temp = *src;
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        temp.channels[i].events.data = NULL;
    }
    temp.comments.text = NULL;
    temp.comments.metadata.data = NULL;
    temp.comments.metadata.count = 0;
    temp.comments.metadata.capacity = 0;

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (src->channels[i].events.data != NULL && src->channels[i].events.capacity > 0)
        {
            temp.channels[i].events.data = (organya_event *)ORG_MALLOC(src->channels[i].events.capacity * sizeof(organya_event));
            if (temp.channels[i].events.data == NULL)
            {
                organya_song_deinit(&temp);
                return ORG_RESULT_MEMORY_ERROR;
            }

            memcpy(temp.channels[i].events.data, src->channels[i].events.data, src->channels[i].events.count * sizeof(organya_event));
        }
        else
        {
            temp.channels[i].events.count = 0;
            temp.channels[i].events.capacity = 0;
        }
    }

    if (src->comments.text != NULL)
    {
        size_t len = strlen(src->comments.text);

        temp.comments.text = (char *)ORG_MALLOC(len + 1);
        if (temp.comments.text == NULL)
        {
            organya_song_deinit(&temp);
            return ORG_RESULT_MEMORY_ERROR;
        }
        memcpy(temp.comments.text, src->comments.text, len + 1);
    }

    if (src->comments.metadata.data != NULL)
    {
        size_t len = sizeof(organya_metadata_chunk) * src->comments.metadata.capacity;

        temp.comments.metadata.data = (organya_metadata_chunk *)ORG_MALLOC(len);
        if (temp.comments.metadata.data == NULL)
        {
            organya_song_deinit(&temp);
            return ORG_RESULT_MEMORY_ERROR;
        }

        temp.comments.metadata.capacity = src->comments.metadata.capacity;

        for (i = 0; i < src->comments.metadata.count; ++i)
        {
            temp.comments.metadata.data[i].label = src->comments.metadata.data[i].label;
            temp.comments.metadata.data[i].length = src->comments.metadata.data[i].length;

            temp.comments.metadata.data[i].data = (org_uint8 *)ORG_MALLOC(src->comments.metadata.data[i].length);
            if (temp.comments.metadata.data[i].data == NULL)
            {
                organya_song_deinit(&temp);
                return ORG_RESULT_MEMORY_ERROR;
            }

            ++temp.comments.metadata.count;
            memcpy(
                (org_uint8 *)(temp.comments.metadata.data[i].data),
                (org_uint8 *)(src->comments.metadata.data[i].data),
                src->comments.metadata.data[i].length
            );
        }
    }

    *dst = temp;
    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_read(organya_song *song, const org_uint8 *song_data, size_t data_length)
{
    size_t i, j;
    size_t offset;
    org_uint16 version;

    if (song == NULL || song_data == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Sanity check */
    if (data_length < ORG_MIN_SONG_SIZE)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    offset = 0;

    /* .org files always start with "Org-" */
    if (ORG_READ_32_LE(&song_data[offset]) != ORG_CHUNK_LABEL('O','r','g','-'))
    {
        return ORG_RESULT_FILE_ERROR;
    }

    offset += 4;

    /* Read and check version (read done manually here as it's in ASCII) */
    if (song_data[offset] < 48 || song_data[offset] > 57 || song_data[offset + 1] < 48 || song_data[offset + 1] > 57)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    version = (song_data[offset] - 48) * 10 + (song_data[offset + 1] - 48); offset += 2;
    if (version < 1 || version > 3) /* Org-01, Org-02, Org-03 */
    {
        return ORG_RESULT_FILE_ERROR;
    }

    /* Clear the previous song data */
    organya_song_clean(song);

    /* Read song header */
    song->tempo_ms = ORG_READ_16_LE(&song_data[offset]); offset += 2;
    song->beats = ORG_READ_8_LE(&song_data[offset]); ++offset;
    song->steps = ORG_READ_8_LE(&song_data[offset]); ++offset;
    song->repeat_start = (org_int32)ORG_READ_32_LE(&song_data[offset]); offset += 4;
    song->repeat_end = (org_int32)ORG_READ_32_LE(&song_data[offset]); offset += 4;

    /* Read channel headers */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        song->channels[i].finetune = ORG_READ_16_LE(&song_data[offset]); offset += 2;
        song->channels[i].instrument = ORG_READ_8_LE(&song_data[offset]); ++offset;

        /* Org-01 doesn't have this option, but there's still a byte here in the file structure */
        song->channels[i].pizzicato = (version > 1 ? ORG_READ_8_LE(&song_data[offset]) : 0); ++offset;

        song->channels[i].events.count = ORG_READ_16_LE(&song_data[offset]); offset += 2;
    }

    /* Read event data */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (song->channels[i].events.count == 0)
        {
            /* No events here */
            song->channels[i].events.capacity = 0;
            song->channels[i].events.data = NULL;
            continue;
        }

        /* Check file size. Each event is worth 8 bytes */
        if ((song->channels[i].events.count * 8) > data_length - offset)
        {
            organya_song_clean(song);
            return ORG_RESULT_FILE_ERROR;
        }

        /* Allocate event list */
        song->channels[i].events.capacity = organya_internal_next_pow_2(song->channels[i].events.count);
        song->channels[i].events.data = (organya_event *)ORG_MALLOC(song->channels[i].events.capacity * sizeof(organya_event));
        if (song->channels[i].events.data == NULL)
        {
            organya_song_clean(song);
            return ORG_RESULT_MEMORY_ERROR;
        }

        /* Read events */
        for (j = 0; j < song->channels[i].events.count; j++)
        {
            song->channels[i].events.data[j].position = (org_int32)ORG_READ_32_LE(&song_data[offset + j * 4]);
            song->channels[i].events.data[j].pitch = ORG_READ_8_LE(&song_data[offset + song->channels[i].events.count * 4 + j]);
            song->channels[i].events.data[j].length = ORG_READ_8_LE(&song_data[offset + song->channels[i].events.count * 5 + j]);
            song->channels[i].events.data[j].volume = ORG_READ_8_LE(&song_data[offset + song->channels[i].events.count * 6 + j]);
            song->channels[i].events.data[j].pan = ORG_READ_8_LE(&song_data[offset + song->channels[i].events.count * 7 + j]);
        }

        offset += song->channels[i].events.count * 8;
    }

    /* Check if we have a metadata segment */
    if (6 > data_length - offset)
    {
        return ORG_RESULT_SUCCESS;
    }

    /* Read the OM3MD segment. This is OrgMaker 3's custom metadata block */
    if (memcmp(&song_data[offset], "OM3MD", 5) == 0)
    {
        org_uint8 md_version;
        char *comments;
        size_t comments_length;

        /* Read ascii version number */
        md_version = song_data[offset + 5] - '0';
        offset += 6;

        if (md_version < 1 || md_version > 2) /* OM3MD1, OM3MD2 */
        {
            /* We don't need to fail, just ignore the metadata */
            return ORG_RESULT_SUCCESS;
        }

        if (ORG_COMMENT_STRING_LENGTH * 3 > data_length - offset)
        {
            return ORG_RESULT_SUCCESS;
        }

        memcpy(song->comments.title, &song_data[offset], ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;
        memcpy(song->comments.artist, &song_data[offset], ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;
        memcpy(song->comments.version, &song_data[offset], ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;
        song->comments.title[ORG_COMMENT_STRING_LENGTH] = '\0';
        song->comments.artist[ORG_COMMENT_STRING_LENGTH] = '\0';
        song->comments.version[ORG_COMMENT_STRING_LENGTH] = '\0';

        /* The comments text is a zero-terminated string.
         * We're going to count it manually, to not create a possible overread if the file is invalid */
        for (i = offset; i < data_length && song_data[i] != '\0'; ++i);

        if (i == data_length)
        {
            /* We hit the end, so the string was invalid */
            return ORG_RESULT_SUCCESS;
        }

        comments_length = i - offset;

        /* If the length is 0, the string is empty, so it just stays NULL */
        if (comments_length > 0)
        {
            /* Allocate the string copy */
            comments = (char *)ORG_MALLOC(comments_length + 1);
            if (comments == NULL)
            {
                /* This failed. Loading the comments doesn't need to be as strict, so just stop reading */
                return ORG_RESULT_SUCCESS;
            }

            memcpy(comments, &song_data[offset], comments_length + 1);

            song->comments.text = comments;
        }

        offset = i + 1;

        if (md_version < 2 || 1 > data_length - offset)
        {
            return ORG_RESULT_SUCCESS;
        }

        song->comments.open_comments = ORG_READ_8_LE(&song_data[offset]); ++offset;

        /* Load any custom metadata chunks */
        for (;;)
        {
            organya_metadata_chunk chunk;

            if (8 > data_length - offset)
            {
                break;
            }

            chunk.label = ORG_READ_32_LE(&song_data[offset]); offset += 4;
            chunk.length = ORG_READ_32_LE(&song_data[offset]); offset += 4;

            if (chunk.length == 0)
            {
                continue;
            }

            if (chunk.length > data_length - offset)
            {
                break;
            }

            if (organya_song_set_metadata_chunk(song, &chunk) == ORG_RESULT_SUCCESS)
            {
                memcpy(chunk.data, &song_data[offset], chunk.length);
            }

            offset += chunk.length;
        }
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API size_t organya_song_get_write_length(const organya_song *song, org_bool no_comments)
{
    size_t length, i;

    if (song == NULL)
    {
        return 0;
    }

    length = ORG_MIN_SONG_SIZE;
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        length += song->channels[i].events.count * (4 + 1 + 1 + 1 + 1);
    }

    if (!no_comments)
    {
        length += 6 + ORG_COMMENT_STRING_LENGTH * 3;
        if (song->comments.text != NULL)
        {
            length += strlen(song->comments.text);
        }

        length += 2;

        for (i = 0; i < song->comments.metadata.count; ++i)
        {
            length += 4 + 4 + song->comments.metadata.data[i].length;
        }
    }

    return length;
}

ORG_API organya_result organya_song_write(const organya_song *song, org_uint8 *song_data, size_t data_length, org_bool no_comments)
{
    size_t i, j;
    size_t offset = 0;
    org_uint16 version;

    if (song == NULL || song_data == NULL || data_length < ORG_MIN_SONG_SIZE)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Write header */
    ORG_WRITE_32_LE(&song_data[offset], ORG_CHUNK_LABEL('O','r','g','-')); offset += 4;

    version = organya_internal_song_get_file_version(song);
    song_data[offset] = (org_uint8)(version / 10 + 48);
    song_data[offset + 1] = (org_uint8)(version % 10 + 48);
    offset += 2;

    ORG_WRITE_16_LE(&song_data[offset], song->tempo_ms); offset += 2;
    ORG_WRITE_8_LE(&song_data[offset], song->beats); ++offset;
    ORG_WRITE_8_LE(&song_data[offset], song->steps); ++offset;
    ORG_WRITE_32_LE(&song_data[offset], song->repeat_start); offset += 4;
    ORG_WRITE_32_LE(&song_data[offset], song->repeat_end); offset += 4;

    /* Write channel headers */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        ORG_WRITE_16_LE(&song_data[offset], song->channels[i].finetune); offset += 2;
        ORG_WRITE_8_LE(&song_data[offset], song->channels[i].instrument); ++offset;
        ORG_WRITE_8_LE(&song_data[offset], song->channels[i].pizzicato); ++offset;
        ORG_WRITE_16_LE(&song_data[offset], ORG_MIN(ORG_MAX_EVENTS, song->channels[i].events.count)); offset += 2;
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        size_t event_count = ORG_MIN(ORG_MAX_EVENTS, song->channels[i].events.count);

        if (event_count == 0)
        {
            /* No events here */
            continue;
        }

        /* Check file size. Each event is worth 8 bytes */
        if ((event_count * 8) > data_length - offset)
        {
            return ORG_RESULT_INVALID_ARGS;
        }

        /* Write events */
        for (j = 0; j < event_count; j++)
        {
            ORG_WRITE_32_LE(&song_data[offset + j * 4], song->channels[i].events.data[j].position);
            ORG_WRITE_8_LE(&song_data[offset + event_count * 4 + j], song->channels[i].events.data[j].pitch);
            ORG_WRITE_8_LE(&song_data[offset + event_count * 5 + j], song->channels[i].events.data[j].length);
            ORG_WRITE_8_LE(&song_data[offset + event_count * 6 + j], song->channels[i].events.data[j].volume);
            ORG_WRITE_8_LE(&song_data[offset + event_count * 7 + j], song->channels[i].events.data[j].pan);
        }

        offset += event_count * 8;
    }

    /* Write metadata */
    if (!no_comments)
    {
        size_t text_length = 0;

        if (6 > data_length - offset)
        {
            return ORG_RESULT_INVALID_ARGS;
        }

        memcpy(&song_data[offset], "OM3MD2", 6); /* Always version 2 */
        offset += 6;

        if (ORG_COMMENT_STRING_LENGTH * 3 > data_length - offset)
        {
            return ORG_RESULT_INVALID_ARGS;
        }

        memcpy(&song_data[offset], song->comments.title, ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;
        memcpy(&song_data[offset], song->comments.artist, ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;
        memcpy(&song_data[offset], song->comments.version, ORG_COMMENT_STRING_LENGTH); offset += ORG_COMMENT_STRING_LENGTH;

        if (song->comments.text != NULL)
        {
            text_length = strlen(song->comments.text);
        }

        if (text_length + 2 > data_length - offset)
        {
            return ORG_RESULT_INVALID_ARGS;
        }

        if (text_length > 0)
        {
            memcpy(&song_data[offset], song->comments.text, text_length + 1);
        }
        else
        {
            song_data[offset] = '\0';
        }

        offset += text_length + 1;

        ORG_WRITE_8_LE(&song_data[offset], song->comments.open_comments); ++offset;

        for (i = 0; i < song->comments.metadata.count; ++i)
        {
            if (4 + 4 + song->comments.metadata.data[i].length > data_length - offset)
            {
                return ORG_RESULT_INVALID_ARGS;
            }

            ORG_WRITE_32_LE(&song_data[offset], song->comments.metadata.data[i].label); offset += 4;
            ORG_WRITE_32_LE(&song_data[offset], song->comments.metadata.data[i].length); offset += 4;
            memcpy(&song_data[offset], song->comments.metadata.data[i].data, song->comments.metadata.data[i].length);
            offset += song->comments.metadata.data[i].length;
        }
    }

    return ORG_RESULT_SUCCESS;
}

#ifndef ORG_NO_STDIO

ORG_API organya_result organya_song_load_file(organya_song *song, const char *file_path)
{
    organya_result result;
    size_t file_size;
    org_uint8 *buffer;
    FILE *file;
#if defined(_MSC_VER) && _MSC_VER >= 1400
    errno_t err;

    if (song == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Open file */
    err = fopen_s(&file, file_path, "rb");
    if (err != 0)
    {
        return ORG_RESULT_FILE_ERROR;
    }
#else
    if (song == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    file = fopen(file_path, "rb");
#endif

    if (file == NULL)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    /* Seek to end */
    if (fseek(file, 0, SEEK_END))
    {
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Get file size */
    file_size = ftell(file);

    if (file_size == 0 || file_size == ORG_INVALID_INDEX)
    {
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Return to start */
    rewind(file);

    /* Create buffer to store file contents in */
    buffer = (org_uint8 *)ORG_MALLOC(file_size);

    if (buffer == NULL)
    {
        fclose(file);
        return ORG_RESULT_MEMORY_ERROR;
    }

    /* Load file to buffer */
    if (fread(buffer, 1, file_size, file) < file_size)
    {
        ORG_FREE(buffer);
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Close file */
    fclose(file);

    /* Read file data */
    result = organya_song_read(song, buffer, file_size);
    ORG_FREE(buffer);
    return result;
}

ORG_API organya_result organya_song_save_file(const organya_song *song, const char *file_path, org_bool no_comments)
{
    organya_result result;
    size_t file_size, size_written;
    org_uint8 *buffer;
    FILE *file;
#if defined(_MSC_VER) && _MSC_VER >= 1400
    errno_t err;

    if (song == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Open file */
    err = fopen_s(&file, file_path, "wb");
    if (err != 0)
    {
        return ORG_RESULT_FILE_ERROR;
    }
#else
    if (song == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    file = fopen(file_path, "wb");
#endif

    if (file == NULL)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    /* Get file size */
    file_size = organya_song_get_write_length(song, no_comments);
    if (file_size == 0)
    {
        fclose(file);
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Create buffer to store file contents in */
    buffer = (org_uint8 *)ORG_MALLOC(file_size);
    if (buffer == NULL)
    {
        fclose(file);
        return ORG_RESULT_MEMORY_ERROR;
    }

    /* Write file to buffer */
    result = organya_song_write(song, buffer, file_size, no_comments);
    if (result != ORG_RESULT_SUCCESS)
    {
        ORG_FREE(buffer);
        fclose(file);
        return result;
    }

    /* Write out buffer */
    size_written = fwrite(buffer, 1, file_size, file);
    ORG_FREE(buffer);

    if (fclose(file) != 0 || size_written != file_size)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    return ORG_RESULT_SUCCESS;
}

#endif

ORG_API size_t organya_song_get_event_count(const organya_song *song, size_t channel)
{
    return (song == NULL || channel >= ORG_CHANNEL_COUNT) ? 0 : song->channels[channel].events.count;
}

ORG_API organya_result organya_song_get_event(const organya_song *song, size_t channel, org_int32 position, organya_event *out_event)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 0);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    if (out_event != NULL)
    {
        *out_event = song->channels[channel].events.data[index];
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API size_t organya_song_get_event_index(const organya_song *song, size_t channel, org_int32 position)
{
    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_INVALID_INDEX;
    }

    return organya_internal_song_get_event_index(song, channel, position, 0);
}

ORG_API size_t organya_song_find_event_before(const organya_song *song, size_t channel, org_int32 position)
{
    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_INVALID_INDEX;
    }

    return organya_internal_song_get_event_index(song, channel, position, 1);
}

ORG_API size_t organya_song_find_event_after(const organya_song *song, size_t channel, org_int32 position)
{
    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_INVALID_INDEX;
    }

    return organya_internal_song_get_event_index(song, channel, position, 2);
}

ORG_API size_t organya_song_find_note(const organya_song *song, size_t channel, org_int32 position)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_INVALID_INDEX;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 1);
    if (index == ORG_INVALID_INDEX)
    {
        return index;
    }

    do
    {
        const organya_event *ev = &song->channels[channel].events.data[index];
        if ((org_uint32)position - (org_uint32)ev->position >= ORG_MAX_NOTE_LENGTH)
        {
            break;
        }

        if (ev->pitch == ORG_PROPERTY_NOT_USED)
        {
            continue;
        }

        if ((org_uint32)position - (org_uint32)ev->position < ev->length)
        {
            return index;
        }
    }
    while (index-- > 0);

    return ORG_INVALID_INDEX;
}

ORG_API organya_result organya_song_get_event_at(const organya_song *song, size_t channel, size_t index, organya_event *out_event)
{
    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (index >= song->channels[channel].events.count)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    if (out_event != NULL)
    {
        *out_event = song->channels[channel].events.data[index];
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_event(organya_song *song, size_t channel, const organya_event *event)
{
    size_t i;
    org_bool has = ORG_FALSE;
    organya_event *new_event;

    if (song == NULL || event == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (song->channels[channel].events.data == NULL)
    {
        song->channels[channel].events.data = (organya_event *)ORG_MALLOC(sizeof(organya_event) * 16);
        if (song->channels[channel].events.data == NULL)
        {
            return ORG_RESULT_MEMORY_ERROR;
        }

        song->channels[channel].events.capacity = 16;
    }

    i = organya_internal_song_get_event_index(song, channel, event->position, 2);
    if (i == ORG_INVALID_INDEX)
    {
        i = song->channels[channel].events.count;
    }
    else if (song->channels[channel].events.data[i].position == event->position)
    {
        has = ORG_TRUE;
    }

    if (!has)
    {
        if (song->channels[channel].events.count >= ORG_MAX_EVENTS)
        {
            return ORG_RESULT_LIMIT_EXCEEDED;
        }

        if (song->channels[channel].events.count + 1 > song->channels[channel].events.capacity)
        {
            organya_event *ev = (organya_event *)ORG_REALLOC(
                song->channels[channel].events.data,
                song->channels[channel].events.capacity * 2 * sizeof(organya_event)
            );
            if (ev == NULL)
            {
                return ORG_RESULT_MEMORY_ERROR;
            }

            song->channels[channel].events.data = ev;
            song->channels[channel].events.capacity *= 2;
        }

        if (i < song->channels[channel].events.count)
        {
            memmove(&song->channels[channel].events.data[i + 1], &song->channels[channel].events.data[i],
                    (song->channels[channel].events.count - i) * sizeof(organya_event));
        }

        ++song->channels[channel].events.count;
    }

    new_event = &song->channels[channel].events.data[i];

    new_event->position = event->position;
    new_event->pitch = (event->pitch > ORG_MAX_PITCH && event->pitch < ORG_PROPERTY_NOT_USED) ? ORG_PROPERTY_NOT_USED : event->pitch;
    new_event->length = (event->length == 0 || new_event->pitch == ORG_PROPERTY_NOT_USED) ? 1 : event->length;
    new_event->volume = event->volume;
    new_event->pan = (event->pan > ORG_MAX_PAN && event->pan < ORG_PROPERTY_NOT_USED) ? ORG_PROPERTY_NOT_USED : event->pan;

    if (new_event->pitch != ORG_PROPERTY_NOT_USED)
    {
        size_t j = i;

        /* Make sure the previous note's length does not overlap this one: */
        while (j-- > 0)
        {
            organya_event *ev = &song->channels[channel].events.data[j];
            /* If it's too far back, it will never reach, so we can stop looking */
            if ((org_uint32)new_event->position - (org_uint32)ev->position >= ORG_MAX_NOTE_LENGTH)
            {
                break;
            }

            if (ev->pitch == ORG_PROPERTY_NOT_USED)
            {
                continue;
            }

            if ((org_uint32)new_event->position - (org_uint32)ev->position < ev->length)
            {
                ev->length = (org_uint8)((org_uint32)new_event->position - (org_uint32)ev->position);
            }
        }

        /* Do the same but for this note's length: */
        j = i;
        while (++j < song->channels[channel].events.count)
        {
            organya_event *ev = &song->channels[channel].events.data[j];
            if ((org_uint32)ev->position - (org_uint32)new_event->position >= new_event->length)
            {
                break;
            }

            if (ev->pitch == ORG_PROPERTY_NOT_USED)
            {
                continue;
            }

            if ((org_uint32)ev->position - (org_uint32)new_event->position < new_event->length)
            {
                new_event->length = (org_uint8)((org_uint32)ev->position - (org_uint32)new_event->position);
            }
        }
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_remove_event(organya_song *song, size_t channel, org_int32 position)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 0);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    --song->channels[channel].events.count;
    memmove(&song->channels[channel].events.data[index], &song->channels[channel].events.data[index + 1],
            (song->channels[channel].events.count - index) * sizeof(organya_event));

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_clear_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length)
{
    size_t index;
    size_t count = 0;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 2);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    while (index + count < song->channels[channel].events.count && (org_uint32)song->channels[channel].events.data[index + count].position - (org_uint32)position < length)
    {
        ++count;
    }

    if (count == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    song->channels[channel].events.count -= count;
    memmove(&song->channels[channel].events.data[index], &song->channels[channel].events.data[index + count],
            (song->channels[channel].events.count - index) * sizeof(organya_event));

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_insert_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    /* We don't need to modify the list at all here, since no note's order will change */
    index = organya_internal_song_get_event_index(song, channel, position, 2);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    if (length > (org_uint32)0x7FFFFFFF - (org_uint32)song->channels[channel].events.data[song->channels[channel].events.count - 1].position)
    {
        return ORG_RESULT_LIMIT_EXCEEDED;
    }

    for (; index < song->channels[channel].events.count; ++index)
    {
        song->channels[channel].events.data[index].position += length;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_delete_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length)
{
    organya_result result;
    size_t index, first;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    result = organya_song_clear_range(song, channel, position, length);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    first = organya_internal_song_get_event_index(song, channel, position, 2);
    if (first == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    for (index = first; index < song->channels[channel].events.count; ++index)
    {
        song->channels[channel].events.data[index].position -= length;
    }

    for (index = first; index < song->channels[channel].events.count && song->channels[channel].events.data[index].pitch == ORG_PROPERTY_NOT_USED; ++index);
    if (index == song->channels[channel].events.count)
    {
        return ORG_RESULT_SUCCESS;
    }

    while (first-- > 0)
    {
        organya_event *ev = &song->channels[channel].events.data[first];
        if ((org_uint32)song->channels[channel].events.data[index].position - (org_uint32)ev->position >= ORG_MAX_NOTE_LENGTH)
        {
            break;
        }

        if (ev->pitch == ORG_PROPERTY_NOT_USED)
        {
            continue;
        }

        if ((org_uint32)song->channels[channel].events.data[index].position - (org_uint32)ev->position < ev->length)
        {
            ev->length = (org_uint8)((org_uint32)song->channels[channel].events.data[index].position - (org_uint32)ev->position);
        }
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_transpose_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT || amount < -ORG_MAX_PITCH || amount > ORG_MAX_PITCH)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0 || amount == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 2);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    for (; index < song->channels[channel].events.count && (org_uint32)song->channels[channel].events.data[index].position - (org_uint32)position < length; ++index)
    {
        org_uint8 pitch = song->channels[channel].events.data[index].pitch;
        if (pitch == ORG_PROPERTY_NOT_USED)
        {
            continue;
        }

        if (amount < 0 && pitch < -amount)
        {
            pitch = 0;
        }
        else if (amount > 0 && pitch > ORG_MAX_PITCH - amount)
        {
            pitch = ORG_MAX_PITCH;
        }
        else
        {
            pitch = (org_uint8)(pitch + amount);
        }

        song->channels[channel].events.data[index].pitch = pitch;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_amplify_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT || amount < -ORG_MAX_VOLUME || amount > ORG_MAX_VOLUME)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0 || amount == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 2);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    for (; index < song->channels[channel].events.count && (org_uint32)song->channels[channel].events.data[index].position - (org_uint32)position < length; ++index)
    {
        org_uint8 volume = song->channels[channel].events.data[index].volume;
        if (volume == ORG_PROPERTY_NOT_USED)
        {
            continue;
        }

        if (amount < 0 && volume < -amount)
        {
            volume = 0;
        }
        else if (amount > 0 && volume > ORG_MAX_VOLUME - amount)
        {
            volume = ORG_MAX_VOLUME;
        }
        else
        {
            volume = (org_uint8)(volume + amount);
        }

        song->channels[channel].events.data[index].volume = volume;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_pan_range(organya_song *song, size_t channel, org_int32 position, org_uint32 length, org_int32 amount)
{
    size_t index;

    if (song == NULL || channel >= ORG_CHANNEL_COUNT || amount < -ORG_MAX_PAN || amount > ORG_MAX_PAN)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (length == 0 || amount == 0)
    {
        return ORG_RESULT_SUCCESS;
    }

    index = organya_internal_song_get_event_index(song, channel, position, 2);
    if (index == ORG_INVALID_INDEX)
    {
        return ORG_RESULT_SUCCESS;
    }

    for (; index < song->channels[channel].events.count && (org_uint32)song->channels[channel].events.data[index].position - (org_uint32)position < length; ++index)
    {
        org_uint8 pan = song->channels[channel].events.data[index].pan;
        if (pan == ORG_PROPERTY_NOT_USED)
        {
            continue;
        }

        if (amount < 0 && pan < -amount)
        {
            pan = 0;
        }
        else if (amount > 0 && pan > ORG_MAX_PAN - amount)
        {
            pan = ORG_MAX_PAN;
        }
        else
        {
            pan = (org_uint8)(pan + amount);
        }

        song->channels[channel].events.data[index].pan = pan;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_swap_channels(organya_song *song, size_t channel_a, size_t channel_b)
{
    if (song == NULL || channel_a >= ORG_CHANNEL_COUNT || channel_b >= ORG_CHANNEL_COUNT)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (channel_a == channel_b)
    {
        return ORG_RESULT_SUCCESS;
    }

    if ((channel_a < ORG_MELODY_CHANNEL_COUNT) == (channel_b < ORG_MELODY_CHANNEL_COUNT))
    {
        organya_channel temp = song->channels[channel_a];
        song->channels[channel_a] = song->channels[channel_b];
        song->channels[channel_b] = temp;
    }
    else
    {
        /* Leave instruments alone if the channels are not the same type */
        struct organya_event_list temp = song->channels[channel_a].events;
        song->channels[channel_a].events = song->channels[channel_b].events;
        song->channels[channel_b].events = temp;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_settings(organya_song *dst, const organya_song *src)
{
    size_t i;

    if (dst == NULL || src == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    dst->tempo_ms = src->tempo_ms;
    dst->beats = src->beats;
    dst->steps = src->steps;
    dst->repeat_start = src->repeat_start;
    dst->repeat_end = src->repeat_end;

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        dst->channels[i].instrument = src->channels[i].instrument;
        dst->channels[i].finetune = src->channels[i].finetune;
        dst->channels[i].pizzicato = src->channels[i].pizzicato;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API org_bool organya_song_needs_repair(const organya_song *song)
{
    size_t i, j;

    if (song == NULL)
    {
        return ORG_FALSE;
    }

    if (song->tempo_ms == 0 || song->beats == 0 || song->steps == 0)
    {
        return ORG_TRUE;
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        const organya_channel *channel = &song->channels[i];
        const organya_event *note = NULL;

        /* Check channel settings */
        if (i < ORG_MELODY_CHANNEL_COUNT)
        {
            if (channel->instrument >= ORG_WAVETABLE_COUNT)
            {
                return ORG_TRUE;
            }
        }
        else if (channel->instrument >= ORG_PERCUSSION_COUNT)
        {
            return ORG_TRUE;
        }

        /* Check events */
        for (j = 0; j < channel->events.count; ++j)
        {
            const organya_event *ev = &channel->events.data[j];

            if ((ev->pitch > ORG_MAX_PITCH && ev->pitch != ORG_PROPERTY_NOT_USED)
                    || (ev->pan > ORG_MAX_PAN && ev->pan != ORG_PROPERTY_NOT_USED)
                    || ev->length == 0
                    || (ev->pitch == ORG_PROPERTY_NOT_USED && ev->length != 1))
            {
                return ORG_TRUE;
            }

            /* Positions must go up, and there can only be 1 per step */
            if (j > 0 && ev->position <= channel->events.data[j - 1].position)
            {
                return ORG_TRUE;
            }

            if (ev->pitch == ORG_PROPERTY_NOT_USED)
            {
                continue;
            }

            /* Notes must not overlap the next note */
            if (note != NULL && (org_uint32)ev->position - (org_uint32)note->position < note->length)
            {
                return ORG_TRUE;
            }

            note = ev;
        }
    }

    return ORG_FALSE;
}

ORG_API organya_result organya_song_repair(organya_song *song)
{
    size_t i, j, kept;
    size_t largest = 0;
    size_t width, low, mid, high, a, b, k;
    organya_event *buffer = NULL;
    organya_event *src, *dst, *temp;

    if (song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (!organya_song_needs_repair(song))
    {
        return ORG_RESULT_NOT_FOUND;
    }

    /* Find the largest channel that needs sorting */
    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        for (j = 1; j < song->channels[i].events.count; ++j)
        {
            if (song->channels[i].events.data[j].position <= song->channels[i].events.data[j - 1].position)
            {
                largest = ORG_MAX(largest, song->channels[i].events.count);
                break;
            }
        }
    }

    /* Create a temporary buffer to store the sorted events */
    if (largest > 0)
    {
        buffer = (organya_event *)ORG_MALLOC(largest * sizeof(organya_event));
        if (buffer == NULL)
        {
            return ORG_RESULT_MEMORY_ERROR;
        }
    }

    /* Fix song settings */
    if (song->tempo_ms == 0)
    {
        song->tempo_ms = 1;
    }

    if (song->beats == 0)
    {
        song->beats = 1;
    }

    if (song->steps == 0)
    {
        song->steps = 1;
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        organya_channel *channel = &song->channels[i];
        organya_event *events = channel->events.data;
        organya_event *note = NULL;
        org_bool sorted = ORG_TRUE;

        /* Fix channel settings */
        if (i < ORG_MELODY_CHANNEL_COUNT)
        {
            if (channel->instrument >= ORG_WAVETABLE_COUNT)
            {
                channel->instrument = (org_uint8)(i * 11);
            }
        }
        else if (channel->instrument >= ORG_PERCUSSION_COUNT)
        {
            channel->instrument = organya_default_percussion[i - ORG_MELODY_CHANNEL_COUNT];
        }

        /* Fix event values */
        for (j = 0; j < channel->events.count; ++j)
        {
            if (events[j].pitch > ORG_MAX_PITCH && events[j].pitch != ORG_PROPERTY_NOT_USED)
            {
                events[j].pitch = ORG_PROPERTY_NOT_USED;
            }

            if (events[j].pan > ORG_MAX_PAN && events[j].pan != ORG_PROPERTY_NOT_USED)
            {
                events[j].pan = ORG_PROPERTY_NOT_USED;
            }

            if (events[j].length == 0 || events[j].pitch == ORG_PROPERTY_NOT_USED)
            {
                events[j].length = 1;
            }

            if (j > 0 && events[j].position <= events[j - 1].position)
            {
                sorted = ORG_FALSE;
            }
        }

        /* Sort events by position */
        if (!sorted)
        {
            src = events;
            dst = buffer;

            for (width = 1; width < channel->events.count; width *= 2)
            {
                for (low = 0; low < channel->events.count; low += width * 2)
                {
                    mid = ORG_MIN(low + width, channel->events.count);
                    high = ORG_MIN(low + width * 2, channel->events.count);
                    a = low;
                    b = mid;
                    k = low;

                    while (a < mid && b < high)
                    {
                        dst[k++] = (src[b].position < src[a].position) ? src[b++] : src[a++];
                    }

                    while (a < mid)
                    {
                        dst[k++] = src[a++];
                    }

                    while (b < high)
                    {
                        dst[k++] = src[b++];
                    }
                }

                temp = src;
                src = dst;
                dst = temp;
            }

            if (src != events)
            {
                memcpy(events, src, channel->events.count * sizeof(organya_event));
            }

            /* Keep only the first event at each position */
            kept = 1;
            for (j = 1; j < channel->events.count; ++j)
            {
                if (events[j].position != events[kept - 1].position)
                {
                    events[kept++] = events[j];
                }
            }

            channel->events.count = kept;
        }

        /* Shorten notes that overlap the next note */
        for (j = 0; j < channel->events.count; ++j)
        {
            if (events[j].pitch == ORG_PROPERTY_NOT_USED)
            {
                continue;
            }

            if (note != NULL && (org_uint32)events[j].position - (org_uint32)note->position < note->length)
            {
                note->length = (org_uint8)((org_uint32)events[j].position - (org_uint32)note->position);
            }

            note = &events[j];
        }
    }

    if (buffer != NULL)
    {
        ORG_FREE(buffer);
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_title(organya_song *song, const char *title)
{
    size_t len;

    if (song == NULL || title == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    len = ORG_MIN(ORG_COMMENT_STRING_LENGTH, strlen(title));
    memcpy(song->comments.title, title, len);
    memset(&song->comments.title[len], 0, (ORG_COMMENT_STRING_LENGTH + 1) - len);
    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_artist(organya_song *song, const char *artist)
{
    size_t len;

    if (song == NULL || artist == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    len = ORG_MIN(ORG_COMMENT_STRING_LENGTH, strlen(artist));
    memcpy(song->comments.artist, artist, len);
    memset(&song->comments.artist[len], 0, (ORG_COMMENT_STRING_LENGTH + 1) - len);
    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_version(organya_song *song, const char *version)
{
    size_t len;

    if (song == NULL || version == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    len = ORG_MIN(ORG_COMMENT_STRING_LENGTH, strlen(version));
    memcpy(song->comments.version, version, len);
    memset(&song->comments.version[len], 0, (ORG_COMMENT_STRING_LENGTH + 1) - len);
    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_comments(organya_song *song, const char *text)
{
    size_t len;
    char *new_text;

    if (song == NULL || text == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    len = strlen(text);
    if (len == 0)
    {
        if (song->comments.text != NULL)
        {
            ORG_FREE(song->comments.text);
            song->comments.text = NULL;
        }

        return ORG_RESULT_SUCCESS;
    }

    new_text = (char *)ORG_MALLOC(len + 1);
    if (new_text == NULL)
    {
        return ORG_RESULT_MEMORY_ERROR;
    }

    memcpy(new_text, text, len + 1);

    if (song->comments.text != NULL)
    {
        ORG_FREE(song->comments.text);
    }

    song->comments.text = new_text;
    return ORG_RESULT_SUCCESS;
}

ORG_API size_t organya_song_get_metadata_chunk_count(const organya_song *song)
{
    if (song == NULL || song->comments.metadata.data == NULL)
    {
        return 0;
    }

    return song->comments.metadata.count;
}

ORG_API organya_result organya_song_get_metadata_chunk(const organya_song *song, org_uint32 label, organya_metadata_chunk *out_chunk)
{
    size_t i;

    if (song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (song->comments.metadata.data == NULL)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    for (i = 0; i < song->comments.metadata.count; ++i)
    {
        if (song->comments.metadata.data[i].label == label)
        {
            /* If out_chunk is NULL, this is effectively a 'has' check */
            if (out_chunk != NULL)
            {
                out_chunk->label = song->comments.metadata.data[i].label;
                out_chunk->length = song->comments.metadata.data[i].length;
                out_chunk->data = song->comments.metadata.data[i].data;
            }

            return ORG_RESULT_SUCCESS;
        }
    }

    return ORG_RESULT_NOT_FOUND;
}

ORG_API organya_result organya_song_get_metadata_chunk_at(const organya_song *song, size_t index, organya_metadata_chunk *out_chunk)
{
    if (song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (song->comments.metadata.data == NULL || index >= song->comments.metadata.count)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    if (out_chunk != NULL)
    {
        out_chunk->label = song->comments.metadata.data[index].label;
        out_chunk->length = song->comments.metadata.data[index].length;
        out_chunk->data = song->comments.metadata.data[index].data;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_song_set_metadata_chunk(organya_song *song, organya_metadata_chunk *chunk)
{
    size_t i;
    org_uint8 *buffer;
    organya_metadata_chunk *found;

    if (song == NULL || chunk == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    found = NULL;
    if (song->comments.metadata.data == NULL)
    {
        song->comments.metadata.data = (organya_metadata_chunk *)ORG_MALLOC(sizeof(organya_metadata_chunk));
        if (song->comments.metadata.data == NULL)
        {
            return ORG_RESULT_MEMORY_ERROR;
        }

        song->comments.metadata.capacity = 1;
    }
    else
    {
        for (i = 0; i < song->comments.metadata.count; ++i)
        {
            if (song->comments.metadata.data[i].label == chunk->label)
            {
                found = &song->comments.metadata.data[i];
                break;
            }
        }
    }

    chunk->data = NULL;

    if (chunk->length == 0)
    {
        if (found == NULL)
        {
            return ORG_RESULT_SUCCESS;
        }

        ORG_FREE(found->data);

        --song->comments.metadata.count;
        *found = song->comments.metadata.data[song->comments.metadata.count];
        return ORG_RESULT_SUCCESS;
    }

    if (found != NULL && found->length == chunk->length)
    {
        buffer = found->data;
    }
    else if (found != NULL)
    {
        buffer = (org_uint8 *)ORG_REALLOC(found->data, chunk->length);
    }
    else
    {
        buffer = (org_uint8 *)ORG_MALLOC(chunk->length);
    }

    if (buffer == NULL)
    {
        return ORG_RESULT_MEMORY_ERROR;
    }

    if (found != NULL)
    {
        size_t shared_len = ORG_MIN(found->length, chunk->length);

        if (chunk->length > shared_len)
        {
            memset(&buffer[shared_len], 0, chunk->length - shared_len);
        }
    }
    else
    {
        memset(buffer, 0, chunk->length);
    }

    if (found == NULL)
    {
        if (song->comments.metadata.count + 1 > song->comments.metadata.capacity)
        {
            void *ptr = ORG_REALLOC(song->comments.metadata.data, sizeof(organya_metadata_chunk) * song->comments.metadata.capacity * 2);
            if (ptr == NULL)
            {
                ORG_FREE(buffer);
                return ORG_RESULT_MEMORY_ERROR;
            }

            song->comments.metadata.data = (organya_metadata_chunk *)ptr;
            song->comments.metadata.capacity *= 2;
        }

        found = &song->comments.metadata.data[song->comments.metadata.count];
        ++song->comments.metadata.count;
    }

    found->label = chunk->label;
    found->length = chunk->length;
    found->data = buffer;
    *chunk = *found;
    return ORG_RESULT_SUCCESS;
}

/* organya_context */

ORG_PRIVATE organya_result organya_internal_context_load_instrument(organya_context *context, size_t channel, org_bool force_percussion)
{
    organya_result result;
    size_t i, j;
    size_t sample_count;
    size_t wave_index;

    const org_uint8 *percussion_data;
    org_uint8 instrument;

    if (!context->has_sounds)
    {
        return ORG_RESULT_SUCCESS;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        for (i = 0; i < ORG_OCTAVE_COUNT; ++i)
        {
            sample_count = organya_wave_size_table[i];

            /* Increase the sound length if pizzicato is enabled.
             * Otherwise it will just sound like a pop. */
            if (context->song.channels[channel].pizzicato)
            {
                sample_count *= (4 + i * 4);
            }

            instrument = context->song.channels[channel].instrument;

            for (j = 0; j < 2; ++j)
            {
                /* Delete old sound if there is one */
                organya_internal_sound_deinit(&context->melody_index[channel].sounds[i][j]);

                if (instrument < ORG_WAVETABLE_COUNT)
                {
                    /* Create sound object */
                    result = organya_internal_sound_init(&context->melody_index[channel].sounds[i][j], context, sample_count);
                    if (result != ORG_RESULT_SUCCESS)
                    {
                        return result;
                    }
                }
            }

            if (instrument >= ORG_WAVETABLE_COUNT)
            {
                continue;
            }

            /* Load waveform into sound */
            wave_index = 0;

            for (j = 0; j < sample_count; ++j)
            {
                /* Set both sound's samples */
                context->melody_index[channel].sounds[i][0].data[j] = context->melody_index[channel].sounds[i][1].data[j] =
                        context->melody_wave_data[instrument * 0x100 + wave_index];

                wave_index = (wave_index + (0x100 / organya_wave_size_table[i])) & 0xFF;
            }
        }

        return ORG_RESULT_SUCCESS;
    }

    channel -= ORG_MELODY_CHANNEL_COUNT;

    if (context->compat_flags & ORG_COMPAT_CS_PERCUSSION && !force_percussion && context->percussion_index[channel].sound.data != NULL)
    {
        return ORG_RESULT_SUCCESS;
    }

    /* Delete old sound if there is one */
    organya_internal_sound_deinit(&context->percussion_index[channel].sound);

    if (context->compat_flags & ORG_COMPAT_CS_PERCUSSION)
    {
        instrument = organya_default_percussion[channel];
    }
    else
    {
        instrument = context->song.channels[ORG_MELODY_CHANNEL_COUNT + channel].instrument;
        if (instrument >= ORG_PERCUSSION_COUNT)
        {
            return ORG_RESULT_SUCCESS;
        }
    }

    percussion_data = context->percussion_wave_data[instrument].data;

    if (percussion_data == NULL)
    {
        return ORG_RESULT_SUCCESS;
    }

    /* Read sound length */
    sample_count = context->percussion_wave_data[instrument].length;

    /* Create sound object */
    result = organya_internal_sound_init(&context->percussion_index[channel].sound, context, sample_count);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    /* Read percussion samples */
    for (i = 0; i < sample_count; ++i)
    {
        context->percussion_index[channel].sound.data[i] = percussion_data[i] + 0x80;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_PRIVATE organya_result organya_internal_context_load_instruments(organya_context *context, org_bool force_percussion)
{
    size_t i;
    organya_result result;

    if (!context->has_sounds)
    {
        return ORG_RESULT_SUCCESS;
    }

    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        context->melody_index[i].status.volume = (context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) ? 0 : ORG_DEFAULT_VOLUME;
        context->melody_index[i].status.pan = ORG_DEFAULT_PAN;

        context->melody_index[i].index = 0;
        context->melody_index[i].ticks = 0;
        context->melody_index[i].alt = 0;
    }

    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        context->percussion_index[i].status.volume = (context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) ? 0 : ORG_DEFAULT_VOLUME;
        context->percussion_index[i].status.pan = ORG_DEFAULT_PAN;

        context->percussion_index[i].index = 0;
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        result = organya_internal_context_load_instrument(context, i, force_percussion);
        if (result != ORG_RESULT_SUCCESS)
        {
            return result;
        }
    }

    return ORG_RESULT_SUCCESS;
}

ORG_PRIVATE void organya_internal_context_set_sound_settings(organya_context *context)
{
    size_t i, j, k;

    if (context == NULL)
    {
        return;
    }

    /* Update volume ramp (should be 4ms) */
    /* If ORG_COMPAT_NO_VOLUME_RAMP is enabled, just set this to 1, which will update it immediately */
    context->volume_ramp = (context->compat_flags & ORG_COMPAT_NO_VOLUME_RAMP) ? 1 : (org_uint32)(context->sample_rate * 0.004F);

    if (!context->has_sounds)
    {
        return;
    }

    /* Update all melody sounds data */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        for (j = 0; j < ORG_OCTAVE_COUNT; ++j)
        {
            for (k = 0; k < 2; ++k)
            {
                organya_internal_sound_set_frequency(&context->melody_index[i].sounds[j][k], context->melody_index[i].sounds[j][k].frequency);
            }
        }
    }

    /* Update all percussion sounds data */
    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        organya_internal_sound_set_frequency(&context->percussion_index[i].sound, context->percussion_index[i].sound.frequency);
    }
}

ORG_PRIVATE float organya_internal_context_dither_rng(organya_context *context)
{
    org_uint32 x;

    context->dither_rng = (context->dither_rng * 214013U) + 2531011U;
    x = (context->dither_rng >> 16) & 0x7FFFU;

    return x / 32767.0f - 0.5f;
}

ORG_PRIVATE size_t organya_internal_context_format_samples(
    organya_context *context,
    organya_output_format output_format,
    float *buffer,
    void *output,
    size_t samples)
{
    size_t i;
    size_t write_length = 0;

    for (i = 0; i < samples; ++i)
    {
        size_t index = context->mono_output ? i : i * 2;
        float l = buffer[i * 2 + 0];
        float r = buffer[i * 2 + 1];

        /* Clear the old buffer */
        buffer[i * 2 + 0] = 0;
        buffer[i * 2 + 1] = 0;

        /* Apply context volume */
        l *= context->volume;
        r *= context->volume;

        /* Mix both together if the requested output is mono */
        if (context->mono_output)
        {
            l = l * 0.5F + r * 0.5F;
        }

        /* Convert to selected output format */
        switch (output_format)
        {
            case ORG_OUTPUT_FORMAT_F32:
            {
                write_length += 4;
                ((float *)output)[index + 0] = l;
                if (!context->mono_output)
                {
                    write_length += 4;
                    ((float *)output)[index + 1] = r;
                }
                break;
            }
            case ORG_OUTPUT_FORMAT_S32: /* It's really just a 24 bit conversion */
            {
                write_length += 4;
                l *= 8388607.0F;
                r *= 8388607.0F;
                if (context->dither_output)
                {
                    l += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                    r += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                }
                ((org_int32 *)output)[index + 0] = (org_int32)((org_uint32)(org_int32)ORG_CLAMP(l + (l < 0.0F ? -0.5F : 0.5F), -0x800000, 0x7FFFFF) << 8);
                if (!context->mono_output)
                {
                    write_length += 4;
                    ((org_int32 *)output)[index + 1] = (org_int32)((org_uint32)(org_int32)ORG_CLAMP(r + (r < 0.0F ? -0.5F : 0.5F), -0x800000, 0x7FFFFF) << 8);
                }
                break;
            }
            case ORG_OUTPUT_FORMAT_S16:
            {
                write_length += 2;
                l *= 32767.0F;
                r *= 32767.0F;
                if (context->dither_output)
                {
                    l += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                    r += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                }
                ((org_int16 *)output)[index + 0] = (org_int16)ORG_CLAMP(l + (l < 0.0F ? -0.5F : 0.5F), -0x8000, 0x7FFF);
                if (!context->mono_output)
                {
                    write_length += 2;
                    ((org_int16 *)output)[index + 1] = (org_int16)ORG_CLAMP(r + (r < 0.0F ? -0.5F : 0.5F), -0x8000, 0x7FFF);
                }
                break;
            }
            case ORG_OUTPUT_FORMAT_U8:
            {
                ++write_length;
                l = (l * 127.5F) + 128.0F;
                r = (r * 127.5F) + 128.0F;
                if (context->dither_output)
                {
                    l += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                    r += (organya_internal_context_dither_rng(context) + organya_internal_context_dither_rng(context));
                }
                ((org_uint8 *)output)[index + 0] = (org_uint8)ORG_CLAMP(l + (l < 0.0F ? -0.5F : 0.5F), 0, 0xFF);
                if (!context->mono_output)
                {
                    ++write_length;
                    ((org_uint8 *)output)[index + 1] = (org_uint8)ORG_CLAMP(r + (r < 0.0F ? -0.5F : 0.5F), 0, 0xFF);
                }
                break;
            }
            default:
            {
                break;
            }
        }
    }

    return write_length;
}

ORG_PRIVATE void organya_internal_context_reset_tick_samples(organya_context *context)
{
    context->samples_to_next_tick = 0;

    if (context->compat_flags & ORG_COMPAT_EXACT_TIMING)
    {
        context->tick_remainder = 999;

        if (context->compat_flags & ORG_COMPAT_LEGACY_PAUSING)
        {
            context->samples_to_next_tick = (context->sample_rate / 1000) * context->song.tempo_ms + (context->sample_rate % 1000) * context->song.tempo_ms / 1000;
            context->tick_remainder += (context->sample_rate % 1000) * context->song.tempo_ms % 1000;
            if (context->tick_remainder >= 1000)
            {
                context->tick_remainder -= 1000;
                ++context->samples_to_next_tick;
            }
        }

        context->ms_passed = 0;
    }
    else
    {
        org_int32 rem = ((context->position % 10) * (context->song.tempo_ms % 10)) % 10;

        context->tick_remainder = 99;

        if (context->compat_flags & ORG_COMPAT_LEGACY_PAUSING)
        {
            context->ms_passed = 0;
        }
        else if (context->song.tempo_ms >= 10)
        {
            context->ms_passed = (context->song.tempo_ms + 9) - ((context->song.tempo_ms + 9 + rem) % 10);
        }
        else
        {
            context->ms_passed = (rem == 0) ? 10 : (10 - rem);
        }
    }
}

ORG_PRIVATE size_t organya_internal_context_find_last_note(
    organya_context *context,
    size_t channel,
    org_bool ignore_length,
    org_uint8 *out_volume,
    org_uint8 *out_pan)
{
    size_t i;
    org_uint8 volume = ORG_DEFAULT_VOLUME;
    org_uint8 pan = ORG_DEFAULT_PAN;
    size_t event_count = context->song.channels[channel].events.count;
    size_t play_index = ORG_INVALID_INDEX;

    for (i = 0; i < event_count; ++i)
    {
        organya_event *event = &context->song.channels[channel].events.data[i];

        if (event->position >= context->position)
        {
            break;
        }

        if (event->volume <= ORG_MAX_VOLUME)
        {
            volume = event->volume;
        }

        if (event->pan <= ORG_MAX_PAN)
        {
            pan = event->pan;
        }

        if (event->pitch <= ORG_MAX_PITCH && (ignore_length || (org_uint32)context->position - (org_uint32)event->position <= event->length))
        {
            play_index = i;
        }
    }

    *out_volume = volume;
    *out_pan = pan;
    return play_index;
}

ORG_PRIVATE void organya_internal_context_set_melody_volume(organya_context *context, size_t channel)
{
    if (context->melody_index[channel].status.pitch != ORG_PROPERTY_NOT_USED)
    {
        organya_internal_sound_set_volume(
            &context->melody_index[channel].sounds[context->melody_index[channel].status.pitch / 12][context->melody_index[channel].alt],
            ((context->melody_index[channel].status.volume * context->org_volume / 0x7F) - 0xFF) * 8
        );
    }
    else if (context->compat_flags & ORG_COMPAT_1_0_VOLUME_BUG)
    {
        org_uint8 index = context->melody_index[channel].status.pitch / 12;

        org_uint8 channel_index = (org_uint8)(channel + index / ORG_OCTAVE_COUNT);
        org_uint8 sound_index = index % ORG_OCTAVE_COUNT;

        if (channel_index < ORG_MELODY_CHANNEL_COUNT)
        {
            organya_internal_sound_set_volume(
                &context->melody_index[channel_index].sounds[sound_index][context->melody_index[channel].alt],
                ((context->melody_index[channel].status.volume * context->org_volume / 0x7F) - 0xFF) * 8
            );
        }
    }
}

ORG_PRIVATE void organya_internal_context_play_event(organya_context *context, size_t channel, organya_event *event, org_bool no_play)
{
    size_t i, j;

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        if (event->pitch <= ORG_MAX_PITCH)
        {
            /* Stop old sound */
            if (context->melody_index[channel].status.pitch != ORG_PROPERTY_NOT_USED && !no_play)
            {
                if (!context->song.channels[channel].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG)
                {
                    organya_internal_sound_play(
                        &context->melody_index[channel].sounds[context->melody_index[channel].status.pitch / 12][context->melody_index[channel].alt],
                        ORG_FALSE
                    );
                }

                if (!(context->compat_flags & ORG_COMPAT_1_0_NOTE_CHANGE) || context->melody_index[channel].status.pitch == event->pitch)
                {
                    context->melody_index[channel].alt ^= 1;
                }
            }

            /* Update channel status */
            context->melody_index[channel].status.pitch = event->pitch;
            context->melody_index[channel].ticks = event->length;

            /* Set frequency */
            for (i = 0; i < ORG_OCTAVE_COUNT; ++i)
            {
                for (j = 0; j < 2; ++j)
                {
                    /* The frequency table differed between Organya players and versions.
                     * None of these changes are audible on their own, but they can affect phasing in a noticeable way. */

                    if (context->compat_flags & ORG_COMPAT_2_X_TUNING)
                    {
                        organya_internal_sound_set_frequency(
                            &context->melody_index[channel].sounds[i][j],
                            (org_uint32)((organya_wave_size_table[i]
                                    * organya_frequency_table_alt_2[context->melody_index[channel].status.pitch % 12]
                                    * (1 << i))
                                    / 8.0
                                    + (context->song.channels[channel].finetune - 1000))
                        );
                    }
                    else
                    {
                        organya_internal_sound_set_frequency(
                            &context->melody_index[channel].sounds[i][j],
                            (organya_wave_size_table[i]
                                    * (context->compat_flags & ORG_COMPAT_1_X_TUNING ? organya_frequency_table_alt_1
                                            : organya_frequency_table)[context->melody_index[channel].status.pitch % 12]
                                    * (1 << i))
                                    / 8
                                    + (context->song.channels[channel].finetune - 1000)
                        );
                    }
                }
            }

            /* Play sound */
            if (!no_play)
            {
                organya_internal_sound_play(
                    &context->melody_index[channel].sounds[context->melody_index[channel].status.pitch / 12][context->melody_index[channel].alt],
                    !context->song.channels[channel].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG
                );
            }
        }

        if (event->volume <= ORG_MAX_VOLUME)
        {
            /* Update channel status */
            context->melody_index[channel].status.volume = event->volume;

            /* Set playing volume */
            if (!(context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) || no_play)
            {
                organya_internal_context_set_melody_volume(context, channel);
            }
        }

        if (event->pan <= ORG_MAX_PAN)
        {
            /* Update channel status */
            context->melody_index[channel].status.pan = event->pan;

            /* Set playing pan */
            if (context->melody_index[channel].status.pitch != ORG_PROPERTY_NOT_USED)
            {
                organya_internal_sound_set_pan(
                    &context->melody_index[channel].sounds[context->melody_index[channel].status.pitch / 12][context->melody_index[channel].alt],
                    (organya_panning_table[context->melody_index[channel].status.pan] - 0x100) * 10
                );
            }
        }
    }
    else
    {
        i = channel - ORG_MELODY_CHANNEL_COUNT;

        if (event->pitch <= ORG_MAX_PITCH)
        {
            /* Stop old sound */
            if (!no_play)
            {
                organya_internal_sound_stop(&context->percussion_index[i].sound);
            }

            /* Update channel status */
            context->percussion_index[i].status.pitch = event->pitch;

            /* Set frequency */
            organya_internal_sound_set_frequency(
                &context->percussion_index[i].sound,
                (context->percussion_index[i].status.pitch * 800) + 100
            );

            /* Play new sound */
            if (!no_play)
            {
                organya_internal_sound_play(&context->percussion_index[i].sound, ORG_FALSE);
            }
        }

        if (event->volume <= ORG_MAX_VOLUME)
        {
            /* Update channel status */
            context->percussion_index[i].status.volume = event->volume;

            /* Set playing volume */
            if (!(context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) || no_play)
            {
                organya_internal_sound_set_volume(
                    &context->percussion_index[i].sound,
                    ((context->percussion_index[i].status.volume * context->org_volume / 0x7F) - 0xFF) * 8
                );
            }
        }

        if (event->pan <= ORG_MAX_PAN)
        {
            /* Update channel status */
            context->percussion_index[i].status.pan = event->pan;

            /* Set playing pan */
            organya_internal_sound_set_pan(
                &context->percussion_index[i].sound,
                (organya_panning_table[context->percussion_index[i].status.pan] - 0x100) * 10
            );
        }
    }
}

ORG_PRIVATE void organya_internal_context_seek(organya_context *context, org_int32 position)
{
    size_t i, j;
    organya_event *event;

    context->last_position = position;
    context->position = position;

    /* Get melody indexes */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        context->melody_index[i].index = context->song.channels[i].events.count;

        for (j = 0; j < context->song.channels[i].events.count; ++j)
        {
            event = &context->song.channels[i].events.data[j];

            if (event != NULL && context->position <= event->position)
            {
                context->melody_index[i].index = j;
                break;
            }
        }
    }

    /* Get percussion indexes */
    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        context->percussion_index[i].index = context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.count;

        for (j = 0; j < context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.count; ++j)
        {
            event = &context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.data[j];

            if (event != NULL && context->position <= event->position)
            {
                context->percussion_index[i].index = j;
                break;
            }
        }
    }
}

/* API functions */

ORG_API organya_result organya_context_init(organya_context *context)
{
    return organya_context_init_ex(context, ORG_COMPAT_DEFAULT);
}

ORG_API organya_result organya_context_init_ex(organya_context *context, org_uint32 flags)
{
    organya_result result;
    size_t i;

    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Create song */
    result = organya_song_init(&context->song);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    context->has_sounds = ORG_FALSE;
    context->paused = ORG_TRUE;
    context->position = 0;
    context->last_position = 0;
    context->samples_to_next_tick = 0;
    context->tick_remainder = 0;
    context->ms_passed = 0;
    context->org_volume = (flags & ORG_COMPAT_LEGACY_VOLUME) ? 0x7F : 100;
    context->org_fadeout = ORG_FALSE;

    context->sample_rate = 44100;
    context->volume = 1;
    /* Cubic interpolation (4 point Lagrange) is the same as original Organya playback on Windows Vista and later. */
    context->interpolation = ORG_INTERPOLATION_CUBIC;
    context->output_format = ORG_OUTPUT_FORMAT_F32;
    context->dither_output = ORG_FALSE;
    context->dither_rng = 1;
    context->mono_output = ORG_FALSE;
    context->compat_flags = flags;

    /* Should be 4ms */
    context->volume_ramp = (flags & ORG_COMPAT_NO_VOLUME_RAMP) ? 1 : (org_uint32)(context->sample_rate * 0.004F);

    /* Initialize melody channel status */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        context->melody_index[i].status.volume = (flags & ORG_COMPAT_CS_VOLUME_BUG) ? 0 : ORG_DEFAULT_VOLUME;
        context->melody_index[i].status.pan = ORG_DEFAULT_PAN;

        context->melody_index[i].index = 0;
        context->melody_index[i].ticks = 0;
        context->melody_index[i].alt = 0;
        context->melody_index[i].muted = ORG_FALSE;
        memset(context->melody_index[i].sounds, 0, sizeof(context->melody_index[i].sounds));
    }

    /* Initialize percussion channel status */
    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        context->percussion_index[i].status.volume = (flags & ORG_COMPAT_CS_VOLUME_BUG) ? 0 : ORG_DEFAULT_VOLUME;
        context->percussion_index[i].status.pan = ORG_DEFAULT_PAN;

        context->percussion_index[i].index = 0;
        context->percussion_index[i].muted = ORG_FALSE;
        memset(&context->percussion_index[i].sound, 0, sizeof(context->percussion_index[i].sound));
    }

    memset(context->melody_wave_data, 0, sizeof(context->melody_wave_data));
    memset(context->percussion_wave_data, 0, sizeof(context->percussion_wave_data));
    memset(context->scratch_buffer, 0, sizeof(context->scratch_buffer));
    return ORG_RESULT_SUCCESS;
}

ORG_API void organya_context_deinit(organya_context *context)
{
    size_t i;

    if (context == NULL)
    {
        return;
    }

    /* Unload song from context and destroy it */
    organya_context_unload_song(context);
    organya_song_deinit(&context->song);

    context->has_sounds = ORG_FALSE;

    /* Delete percussion samples */
    for (i = 0; i < ORG_PERCUSSION_COUNT; ++i)
    {
        if (context->percussion_wave_data[i].data != NULL)
        {
            ORG_FREE(context->percussion_wave_data[i].data);
            context->percussion_wave_data[i].data = NULL;
        }
    }
}

ORG_API organya_result organya_context_read_soundbank(organya_context *context, const org_uint8 *bank_data, size_t data_length)
{
    size_t i;
    size_t offset;
    org_bool resume = ORG_FALSE;
    organya_result result = ORG_RESULT_SUCCESS;
    org_uint32 lengths[ORG_PERCUSSION_COUNT];
    org_uint8 *samples[ORG_PERCUSSION_COUNT];

    if (context == NULL || bank_data == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (data_length < ORG_MIN_SOUNDBANK_SIZE)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    for (i = 0; i < ORG_PERCUSSION_COUNT; ++i)
    {
        samples[i] = NULL;
    }

    offset = ORG_WAVETABLE_COUNT * 0x100;

    /* Read percussion sample data */
    for (i = 0; i < ORG_PERCUSSION_COUNT; ++i)
    {
        if (4 > data_length - offset)
        {
            result = ORG_RESULT_FILE_ERROR;
            break;
        }

        lengths[i] = ORG_READ_32_LE(&bank_data[offset]);
        offset += 4;

        if (lengths[i] == 0)
        {
            /* Invalid sample */
            continue;
        }

        if (lengths[i] > data_length - offset)
        {
            result = ORG_RESULT_FILE_ERROR;
            break;
        }

        samples[i] = (org_uint8 *)ORG_MALLOC(lengths[i]);
        if (samples[i] == NULL)
        {
            result = ORG_RESULT_MEMORY_ERROR;
            break;
        }

        memcpy(samples[i], &bank_data[offset], lengths[i]);
        offset += lengths[i];
    }

    if (result != ORG_RESULT_SUCCESS)
    {
        for (i = 0; i < ORG_PERCUSSION_COUNT; ++i)
        {
            if (samples[i] != NULL)
            {
                ORG_FREE(samples[i]);
            }
        }

        return result;
    }

    if (!context->paused)
    {
        resume = ORG_TRUE;
        organya_context_pause(context);
    }

    /* Replace the soundbank */
    memcpy(context->melody_wave_data, bank_data, ORG_WAVETABLE_COUNT * 0x100);

    for (i = 0; i < ORG_PERCUSSION_COUNT; ++i)
    {
        if (context->percussion_wave_data[i].data != NULL)
        {
            ORG_FREE(context->percussion_wave_data[i].data);
        }

        context->percussion_wave_data[i].length = lengths[i];
        context->percussion_wave_data[i].data = samples[i];
    }

    context->has_sounds = ORG_TRUE;

    result = organya_internal_context_load_instruments(context, ORG_TRUE);

    if (resume)
    {
        organya_context_resume(context);
    }

    return result;
}

#ifndef ORG_NO_STDIO

ORG_API organya_result organya_context_load_soundbank_file(organya_context *context, const char *file_path)
{
    organya_result result;
    size_t file_size;
    org_uint8 *buffer;
    FILE *file;
#if defined(_MSC_VER) && _MSC_VER >= 1400
    errno_t err;

    if (context == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Open file */
    err = fopen_s(&file, file_path, "rb");
    if (err != 0)
    {
        return ORG_RESULT_FILE_ERROR;
    }
#else
    if (context == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    file = fopen(file_path, "rb");
#endif

    if (file == NULL)
    {
        return ORG_RESULT_FILE_ERROR;
    }

    /* Seek to end */
    if (fseek(file, 0, SEEK_END))
    {
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Get file size */
    file_size = ftell(file);

    if (file_size == 0 || file_size == ORG_INVALID_INDEX)
    {
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Return to start */
    rewind(file);

    /* Create buffer to store file contents in */
    buffer = (org_uint8 *)ORG_MALLOC(file_size);

    if (buffer == NULL)
    {
        fclose(file);
        return ORG_RESULT_MEMORY_ERROR;
    }

    /* Load file to buffer */
    if (fread(buffer, 1, file_size, file) < file_size)
    {
        ORG_FREE(buffer);
        fclose(file);
        return ORG_RESULT_FILE_ERROR;
    }

    /* Close file */
    fclose(file);

    /* Read file data */
    result = organya_context_read_soundbank(context, buffer, file_size);
    ORG_FREE(buffer);
    return result;
}

#endif

ORG_API organya_result organya_context_set_sample_rate(organya_context *context, org_uint32 sample_rate)
{
    if (context == NULL || sample_rate < ORG_MIN_SAMPLE_RATE || sample_rate > ORG_MAX_SAMPLE_RATE)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    context->sample_rate = sample_rate;

    /* Update all sounds data */
    organya_internal_context_set_sound_settings(context);

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_context_set_volume(organya_context *context, float volume)
{
    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    context->volume = volume;

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_context_set_interpolation(organya_context *context, organya_interpolation interpolation)
{
    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    context->interpolation = interpolation;

    if (interpolation == ORG_INTERPOLATION_SINC)
    {
        org_int32 k;

        for (k = -ORG_LANCZOS_WINDOW + 1; k <= ORG_LANCZOS_WINDOW; ++k)
        {
            double angle = ORG_PI * k / ORG_LANCZOS_WINDOW;
            context->sinc_window_cos[k + ORG_LANCZOS_WINDOW - 1] = cos(angle);
            context->sinc_window_sin[k + ORG_LANCZOS_WINDOW - 1] = sin(angle);
        }
    }

    /* Update all sounds data */
    organya_internal_context_set_sound_settings(context);

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_context_set_output_format(organya_context *context, organya_output_format output_format, org_bool dither_output)
{
    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    context->output_format = output_format;
    context->dither_output = dither_output;

    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_context_set_mono_output(organya_context *context, org_bool mono_output)
{
    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    context->mono_output = mono_output;
    return ORG_RESULT_SUCCESS;
}

ORG_API organya_result organya_context_set_song(organya_context *context, const organya_song *song)
{
    organya_result result;
    organya_song temp;

    if (context == NULL || song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    /* Copy the song into our temporary structure first */
    result = organya_song_copy(&temp, song);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    /* If it succeeded, we can replace the context's song with it */
    organya_song_deinit(&context->song);
    context->song = temp;

    /* Seek to start */
    organya_internal_context_seek(context, 0);
    context->paused = ORG_TRUE;

    organya_internal_context_reset_tick_samples(context);

    context->org_volume = (context->compat_flags & ORG_COMPAT_LEGACY_VOLUME) ? 0x7F : 100;
    context->org_fadeout = ORG_FALSE;

    /* Create and load instrument data */
    return organya_internal_context_load_instruments(context, ORG_FALSE);
}

ORG_API organya_result organya_context_read_song(organya_context *context, const org_uint8 *song_data, size_t data_length)
{
    organya_result result;

    if (context == NULL || song_data == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    result = organya_song_read(&context->song, song_data, data_length);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    /* Seek to start */
    organya_internal_context_seek(context, 0);
    context->paused = ORG_TRUE;

    organya_internal_context_reset_tick_samples(context);

    context->org_volume = (context->compat_flags & ORG_COMPAT_LEGACY_VOLUME) ? 0x7F : 100;
    context->org_fadeout = ORG_FALSE;

    /* Create and load instrument data */
    return organya_internal_context_load_instruments(context, ORG_FALSE);
}

#ifndef ORG_NO_STDIO

ORG_API organya_result organya_context_load_song_file(organya_context *context, const char *file_path)
{
    organya_result result;

    if (context == NULL || file_path == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    result = organya_song_load_file(&context->song, file_path);
    if (result != ORG_RESULT_SUCCESS)
    {
        return result;
    }

    /* Seek to start */
    organya_internal_context_seek(context, 0);
    context->paused = ORG_TRUE;

    organya_internal_context_reset_tick_samples(context);

    context->org_volume = (context->compat_flags & ORG_COMPAT_LEGACY_VOLUME) ? 0x7F : 100;
    context->org_fadeout = ORG_FALSE;

    /* Create and load instrument data */
    return organya_internal_context_load_instruments(context, ORG_FALSE);
}

#endif

ORG_API void organya_context_unload_song(organya_context *context)
{
    size_t i, j;

    if (context == NULL)
    {
        return;
    }

    /* Destroy all melody sounds */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        for (j = 0; j < ORG_OCTAVE_COUNT; ++j)
        {
            organya_internal_sound_deinit(&context->melody_index[i].sounds[j][0]);
            organya_internal_sound_deinit(&context->melody_index[i].sounds[j][1]);
        }

        context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
    }

    /* Destroy all percussion sounds */
    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        organya_internal_sound_deinit(&context->percussion_index[i].sound);

        context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
    }

    /* Clear song info */
    organya_song_clean(&context->song);
}

ORG_API const organya_song *organya_context_get_song(organya_context *context)
{
    if (context == NULL)
    {
        return NULL;
    }

    return &context->song;
}

ORG_API const organya_comments *organya_context_get_song_comments(organya_context *context)
{
    if (context == NULL)
    {
        return NULL;
    }

    return &context->song.comments;
}

ORG_API org_bool organya_context_is_muted(organya_context *context, size_t channel)
{
    if (context == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return ORG_FALSE;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        return context->melody_index[channel].muted;
    }
    else
    {
        return context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].muted;
    }
}

ORG_API organya_result organya_context_get_position(organya_context *context, org_int32 *out_display_position, org_int32 *out_actual_position)
{
    if (context == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (out_display_position != NULL)
    {
        *out_display_position = context->last_position;
    }

    if (out_actual_position != NULL)
    {
        *out_actual_position = context->position;
    }

    return ORG_RESULT_SUCCESS;
}

ORG_API org_uint32 organya_context_get_playback_length(organya_context *context, org_uint32 plays)
{
    org_int32 start, end;
    org_uint32 first;
    org_uint32 loop;
    org_uint32 repeat;
    org_uint32 steps;
    org_uint32 whole, part, denominator;
    org_uint32 fraction;

    if (context == NULL || context->song.tempo_ms == 0)
    {
        return 0;
    }

    start = context->song.repeat_start;
    end = context->song.repeat_end;
    if (start >= 0 && start < end)
    {
        first = (org_uint32)start;
    }
    else
    {
        first = (end > 0) ? (org_uint32)end : 1;
    }
    loop = (start < end) ? (org_uint32)end - (org_uint32)start : 1;

    if (plays > 0 && loop > (0xFFFFFFFFUL - first) / plays)
    {
        return 0xFFFFFFFFUL;
    }

    repeat = first + loop * plays;
    if (repeat == 0)
    {
        return 0;
    }

    if (repeat == 0xFFFFFFFFUL)
    {
        return 0xFFFFFFFFUL;
    }

    if (context->compat_flags & ORG_COMPAT_EXACT_TIMING)
    {
        steps = repeat + ((context->compat_flags & ORG_COMPAT_LEGACY_PAUSING) ? 1 : 0);

        whole = (context->sample_rate / 1000) * context->song.tempo_ms + (context->sample_rate % 1000) * context->song.tempo_ms / 1000;
        part = (context->sample_rate % 1000) * context->song.tempo_ms % 1000;
        denominator = 1000;
    }
    else
    {
        fraction = ((repeat + 1) % 10 * context->song.tempo_ms + 9) / 10;
        if ((repeat + 1) / 10 > (0xFFFFFFFFUL - fraction) / context->song.tempo_ms)
        {
            return 0xFFFFFFFFUL;
        }

        steps = (repeat + 1) / 10 * context->song.tempo_ms + fraction;

        if (!(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING))
        {
            steps -= (context->song.tempo_ms + 9) / 10;
        }

        whole = context->sample_rate / 100;
        part = context->sample_rate % 100;
        denominator = 100;
    }

    fraction = (steps / denominator) * part + ((steps % denominator) * part + denominator - 1) / denominator;
    if (whole > 0 && steps > (0xFFFFFFFFUL - fraction) / whole)
    {
        return 0xFFFFFFFFUL;
    }

    return steps * whole + fraction;
}

ORG_API organya_result organya_context_get_playback_status(organya_context *context, size_t channel, organya_playback_status *out_status)
{
    if (context == NULL || channel >= ORG_CHANNEL_COUNT || out_status == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (context->paused)
    {
        return ORG_RESULT_NOT_FOUND;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        if (context->melody_index[channel].status.pitch != ORG_PROPERTY_NOT_USED)
        {
            out_status->pitch = context->melody_index[channel].status.pitch;
            out_status->volume = context->melody_index[channel].status.volume;
            out_status->pan = context->melody_index[channel].status.pan;
            return ORG_RESULT_SUCCESS;
        }
    }
    else if (context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].sound.playing
            && context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].status.pitch != ORG_PROPERTY_NOT_USED)
    {
        out_status->pitch = context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].status.pitch;
        out_status->volume = context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].status.volume;
        out_status->pan = context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].status.pan;
        return ORG_RESULT_SUCCESS;
    }

    return ORG_RESULT_NOT_FOUND;
}

ORG_API void organya_context_seek(organya_context *context, org_int32 position)
{
    org_bool resume = ORG_FALSE;

    if (context == NULL)
    {
        return;
    }

    if (!context->paused)
    {
        organya_context_pause(context);
        resume = ORG_TRUE;
    }

    organya_internal_context_seek(context, position);

    if (resume)
    {
        organya_context_resume(context);
    }
}

ORG_API void organya_context_set_mute(organya_context *context, size_t channel, org_bool mute)
{
    if (context == NULL || channel >= ORG_CHANNEL_COUNT)
    {
        return;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        context->melody_index[channel].muted = mute;
    }
    else
    {
        context->percussion_index[channel - ORG_MELODY_CHANNEL_COUNT].muted = mute;
    }
}

ORG_API void organya_context_set_fadeout(organya_context *context, org_bool fadeout)
{
    if (context == NULL)
    {
        return;
    }

    context->org_fadeout = fadeout;
}

ORG_API void organya_context_pause(organya_context *context)
{
    size_t i, j;

    if (context == NULL || context->paused)
    {
        return;
    }

    context->paused = ORG_TRUE;

    organya_internal_context_seek(context, context->last_position);

    if (!(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING))
    {
        for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
        {
            for (j = 0; j < ORG_OCTAVE_COUNT; ++j)
            {
                organya_internal_sound_stop(&context->melody_index[i].sounds[j][0]);
                organya_internal_sound_stop(&context->melody_index[i].sounds[j][1]);
            }

            context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        }

        for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
        {
            organya_internal_sound_stop(&context->percussion_index[i].sound);

            context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        }
    }
    else
    {
        for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
        {
            if (context->melody_index[i].status.pitch != ORG_PROPERTY_NOT_USED)
            {
                if (!context->song.channels[i].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG)
                {
                    organya_internal_sound_play(
                        &context->melody_index[i].sounds[context->melody_index[i].status.pitch / 12][context->melody_index[i].alt],
                        ORG_FALSE
                    );
                }

                context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
            }
        }

        if (context->compat_flags & ORG_COMPAT_CS_PERCUSSION)
        {
            return;
        }

        for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
        {
            organya_internal_sound_stop(&context->percussion_index[i].sound);

            context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        }
    }
}

ORG_API void organya_context_resume(organya_context *context)
{
    size_t i;

    if (context == NULL || !context->paused)
    {
        return;
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        organya_context_stop_note(context, i);
    }

    context->paused = ORG_FALSE;

    organya_internal_context_seek(context, context->position);
    organya_internal_context_reset_tick_samples(context);

    if (context->position != 0 && !(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING))
    {
        for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
        {
            organya_event temp_event;
            org_uint8 volume = ORG_DEFAULT_VOLUME;
            org_uint8 pan = ORG_DEFAULT_PAN;
            organya_event *event;
            double played_ms;
            double resume_pos;
            struct organya_internal_sound *sound;
            org_bool looping = i < ORG_MELODY_CHANNEL_COUNT && (!context->song.channels[i].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG);
            size_t event_index = organya_internal_context_find_last_note(context, i, !looping, &volume, &pan);

            if (event_index >= context->song.channels[i].events.count)
            {
                continue;
            }

            event = &context->song.channels[i].events.data[event_index];

            /* Create a temporary event so it will use the volume/pan values we found */
            temp_event = *event;
            temp_event.volume = volume;
            temp_event.pan = pan;

            organya_internal_context_play_event(context, i, &temp_event, ORG_TRUE);

            if (i < ORG_MELODY_CHANNEL_COUNT)
            {
                context->melody_index[i].status.pitch = event->pitch;
                context->melody_index[i].status.volume = volume;
                context->melody_index[i].status.pan = pan;
                if ((org_uint32)context->position - (org_uint32)event->position <= event->length)
                {
                    context->melody_index[i].ticks = event->length - ((org_uint32)context->position - (org_uint32)event->position);
                }
                else
                {
                    context->melody_index[i].ticks = 0;
                }
                sound = &context->melody_index[i].sounds[event->pitch / 12][context->melody_index[i].alt];
            }
            else
            {
                context->percussion_index[i - ORG_MELODY_CHANNEL_COUNT].status.pitch = event->pitch;
                context->percussion_index[i - ORG_MELODY_CHANNEL_COUNT].status.volume = volume;
                context->percussion_index[i - ORG_MELODY_CHANNEL_COUNT].status.pan = pan;
                sound = &context->percussion_index[i - ORG_MELODY_CHANNEL_COUNT].sound;
            }

            if (sound->context == NULL || sound->data == NULL)
            {
                continue;
            }

            played_ms = (double)((org_uint32)context->position - (org_uint32)event->position) * context->song.tempo_ms;
            resume_pos = sound->position_increment * ((played_ms * (double)context->sample_rate) / 1000.0);

            if (resume_pos < sound->sample_count || looping)
            {
                sound->playing = ORG_TRUE;
                sound->play_started = ORG_TRUE;
                sound->looping = looping;
                sound->silence_timer = 0;

                sound->position = (org_uint32)resume_pos;
                sound->sub_position = (float)(resume_pos - sound->position);

                if (looping)
                {
                    sound->position %= sound->sample_count;
                }
            }
            else
            {
                sound->playing = ORG_FALSE;
                sound->play_started = ORG_FALSE;
            }
        }
    }
}

ORG_API void organya_context_start_note(organya_context *context, size_t channel, org_uint8 pitch, org_uint8 volume, org_uint8 pan)
{
    size_t i, j;

    if (context == NULL || !context->has_sounds || !context->paused || channel >= ORG_CHANNEL_COUNT || pitch > ORG_MAX_PITCH)
    {
        return;
    }

    organya_context_stop_note(context, channel);

    if (volume > ORG_MAX_VOLUME)
    {
        volume = ORG_DEFAULT_VOLUME;
    }

    if (pan > ORG_MAX_PAN)
    {
        pan = ORG_DEFAULT_PAN;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        context->melody_index[channel].status.pitch = pitch;

        /* Set frequency */
        for (i = 0; i < ORG_OCTAVE_COUNT; ++i)
        {
            for (j = 0; j < 2; ++j)
            {
                /* The frequency table differed between Organya players and versions.
                 * None of these changes are audible on their own, but they can affect phasing in a noticeable way. */

                if (context->compat_flags & ORG_COMPAT_2_X_TUNING)
                {
                    organya_internal_sound_set_frequency(
                        &context->melody_index[channel].sounds[i][j],
                        (org_uint32)((organya_wave_size_table[i]
                                * organya_frequency_table_alt_2[pitch % 12]
                                * (1 << i))
                                / 8.0
                                + (context->song.channels[channel].finetune - 1000))
                    );
                }
                else
                {
                    organya_internal_sound_set_frequency(
                        &context->melody_index[channel].sounds[i][j],
                        (organya_wave_size_table[i]
                                * (context->compat_flags & ORG_COMPAT_1_X_TUNING ? organya_frequency_table_alt_1
                                        : organya_frequency_table)[pitch % 12]
                                * (1 << i))
                                / 8
                                + (context->song.channels[channel].finetune - 1000)
                    );
                }
            }
        }

        /* Play sound */
        organya_internal_sound_play(
            &context->melody_index[channel].sounds[pitch / 12][context->melody_index[channel].alt],
            !context->song.channels[channel].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG
        );
        /* Set play_started to true because otherwise this breaks */
        context->melody_index[channel].sounds[pitch / 12][context->melody_index[channel].alt].play_started = ORG_TRUE;

        /* Set playing volume */
        organya_internal_sound_set_volume(
            &context->melody_index[channel].sounds[pitch / 12][context->melody_index[channel].alt],
            ((volume * context->org_volume / 0x7F) - 0xFF) * 8
        );

        /* Set playing pan */
        organya_internal_sound_set_pan(
            &context->melody_index[channel].sounds[pitch / 12][context->melody_index[channel].alt],
            (organya_panning_table[pan] - 0x100) * 10
        );
    }
    else
    {
        i = channel - ORG_MELODY_CHANNEL_COUNT;

        context->percussion_index[i].status.pitch = pitch;

        /* Set frequency */
        organya_internal_sound_set_frequency(&context->percussion_index[i].sound, (pitch * 800) + 100);

        /* Play new sound */
        organya_internal_sound_play(&context->percussion_index[i].sound, ORG_FALSE);

        /* Set playing volume */
        organya_internal_sound_set_volume(
            &context->percussion_index[i].sound,
            ((volume * context->org_volume / 0x7F) - 0xFF) * 8
        );

        /* Set playing pan */
        organya_internal_sound_set_pan(
            &context->percussion_index[i].sound,
            (organya_panning_table[pan] - 0x100) * 10
        );
    }
}

ORG_API void organya_context_stop_note(organya_context *context, size_t channel)
{
    if (context == NULL || !context->has_sounds || !context->paused || channel >= ORG_CHANNEL_COUNT)
    {
        return;
    }

    if (channel < ORG_MELODY_CHANNEL_COUNT)
    {
        if (context->melody_index[channel].status.pitch != ORG_PROPERTY_NOT_USED)
        {
            if (!context->song.channels[channel].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG)
            {
                organya_internal_sound_play(
                    &context->melody_index[channel].sounds[context->melody_index[channel].status.pitch / 12][context->melody_index[channel].alt],
                    ORG_FALSE
                );
            }

            if (!(context->compat_flags & ORG_COMPAT_1_0_NOTE_CHANGE))
            {
                context->melody_index[channel].alt ^= 1;
            }

            context->melody_index[channel].status.pitch = ORG_PROPERTY_NOT_USED;
        }
    }
    else
    {
        size_t i = channel - ORG_MELODY_CHANNEL_COUNT;

        if (context->percussion_index[i].status.pitch != ORG_PROPERTY_NOT_USED)
        {
            /* Stop sound */
            organya_internal_sound_stop(&context->percussion_index[i].sound);

            context->percussion_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
        }
    }
}

ORG_API organya_result organya_context_set_song_settings(organya_context *context, const organya_song *song)
{
    size_t i;
    org_bool resume = ORG_FALSE;
    org_bool needs_update[ORG_CHANNEL_COUNT];
    organya_result result = ORG_RESULT_SUCCESS;

    if (context == NULL || song == NULL)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    if (!context->paused)
    {
        resume = ORG_TRUE;
        organya_context_pause(context);
    }

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        needs_update[i] = context->song.channels[i].instrument != song->channels[i].instrument
                || (i < ORG_MELODY_CHANNEL_COUNT && (context->song.channels[i].pizzicato > 0) != (song->channels[i].pizzicato > 0));
    }

    organya_song_set_settings(&context->song, song);

    for (i = 0; i < ORG_CHANNEL_COUNT; ++i)
    {
        if (needs_update[i])
        {
            result = organya_internal_context_load_instrument(context, i, ORG_FALSE);
            if (result != ORG_RESULT_SUCCESS)
            {
                break;
            }
        }
    }

    if (resume)
    {
        organya_context_resume(context);
    }

    return result;
}

ORG_API void organya_context_tick(organya_context *context)
{
    size_t i;
    org_uint32 lp;
    organya_event *event;

    if (context == NULL)
    {
        return;
    }

    if (context->org_fadeout && context->org_volume > 0)
    {
        context->org_volume -= 2;
        if (context->org_volume < 0)
        {
            context->org_volume = 0;
        }
    }

    /* Tick melody channels */
    for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
    {
        /* Is there another event to handle? */
        if (context->melody_index[i].index < context->song.channels[i].events.count
                && !(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING && context->melody_index[i].muted))
        {
            event = &context->song.channels[i].events.data[context->melody_index[i].index];

            if (context->position == event->position)
            {
                organya_internal_context_play_event(context, i, event, ORG_FALSE);

                ++context->melody_index[i].index;
            }
        }

        /* Tick note length */
        if (context->melody_index[i].ticks == 0)
        {
            if (context->melody_index[i].status.pitch != ORG_PROPERTY_NOT_USED)
            {
                if (!context->song.channels[i].pizzicato || context->compat_flags & ORG_COMPAT_CS_PIZZICATO_BUG)
                {
                    /* Stop old sound */
                    organya_internal_sound_play(
                        &context->melody_index[i].sounds[context->melody_index[i].status.pitch / 12][context->melody_index[i].alt],
                        ORG_FALSE
                    );
                }

                context->melody_index[i].status.pitch = ORG_PROPERTY_NOT_USED;
            }
        }
        else
        {
            --context->melody_index[i].ticks;
        }

        if ((context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG && context->melody_index[i].index < context->song.channels[i].events.count)
                || (!(context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) && context->org_fadeout))
        {
            organya_internal_context_set_melody_volume(context, i);
        }
    }

    /* Tick percussion channels */
    for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
    {
        /* Is there another event to handle? */
        if (context->percussion_index[i].index < context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.count
                && !(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING && context->percussion_index[i].muted))
        {
            event = &context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.data[context->percussion_index[i].index];

            if (context->position == event->position)
            {
                organya_internal_context_play_event(context, ORG_MELODY_CHANNEL_COUNT + i, event, ORG_FALSE);

                ++context->percussion_index[i].index;
            }
        }

        if ((context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG
                && context->percussion_index[i].index < context->song.channels[ORG_MELODY_CHANNEL_COUNT + i].events.count)
                || (!(context->compat_flags & ORG_COMPAT_CS_VOLUME_BUG) && context->org_fadeout))
        {
            organya_internal_sound_set_volume(
                &context->percussion_index[i].sound,
                ((context->percussion_index[i].status.volume * context->org_volume / 0x7F) - 0xFF) * 8
            );
        }
    }

    context->last_position = context->position;
    ++context->position;

    /* Check for repeat */
    if (context->position >= context->song.repeat_end)
    {
        lp = context->last_position;
        organya_internal_context_seek(context, context->song.repeat_start);
        context->last_position = lp;
    }
}

ORG_API size_t organya_context_generate_samples(organya_context *context, void *output, size_t sample_count)
{
    size_t i, j;
    size_t samples_done = 0;
    org_uint8 *p;

    if (context == NULL || output == NULL || sample_count == 0)
    {
        return 0;
    }

    p = (org_uint8 *)output;

    /* Generate samples */
    while (samples_done < sample_count)
    {
        size_t tick_time = (context->paused || context->song.tempo_ms == 0) ? ORG_SCRATCH_BUFFER_LENGTH : context->samples_to_next_tick;
        size_t next_samples = ORG_MIN(sample_count - samples_done, ORG_MIN(tick_time, ORG_SCRATCH_BUFFER_LENGTH));

        if (!context->paused && context->song.tempo_ms > 0)
        {
            if (context->samples_to_next_tick == 0)
            {
                if (context->compat_flags & ORG_COMPAT_EXACT_TIMING)
                {
                    organya_context_tick(context);

                    context->ms_passed += context->song.tempo_ms;

                    context->samples_to_next_tick += (context->sample_rate / 1000) * context->song.tempo_ms + (context->sample_rate % 1000) * context->song.tempo_ms / 1000;
                    context->tick_remainder += (context->sample_rate % 1000) * context->song.tempo_ms % 1000;
                    if (context->tick_remainder >= 1000)
                    {
                        context->tick_remainder -= 1000;
                        ++context->samples_to_next_tick;
                    }
                }
                else
                {
                    while (context->ms_passed >= context->song.tempo_ms)
                    {
                        organya_context_tick(context);

                        context->ms_passed -= context->song.tempo_ms;
                    }

                    context->ms_passed += 10;

                    /* 10 milliseconds */
                    context->samples_to_next_tick += context->sample_rate / 100;
                    context->tick_remainder += context->sample_rate % 100;
                    if (context->tick_remainder >= 100)
                    {
                        context->tick_remainder -= 100;
                        ++context->samples_to_next_tick;
                    }
                }
            }
            context->samples_to_next_tick -= (org_uint32)next_samples;
        }

        if (next_samples == 0)
        {
            continue;
        }

        /* Generate melody samples */
        for (i = 0; i < ORG_MELODY_CHANNEL_COUNT; ++i)
        {
            for (j = 0; j < ORG_OCTAVE_COUNT; ++j)
            {
                if (context->melody_index[i].sounds[j][0].playing || context->melody_index[i].sounds[j][0].silence_timer > 0)
                {
                    organya_internal_sound_generate_samples(
                        &context->melody_index[i].sounds[j][0],
                        (!(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING) && context->melody_index[i].muted) ? NULL : context->scratch_buffer,
                        next_samples
                    );
                }
                if (context->melody_index[i].sounds[j][1].playing || context->melody_index[i].sounds[j][1].silence_timer > 0)
                {
                    organya_internal_sound_generate_samples(
                        &context->melody_index[i].sounds[j][1],
                        (!(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING) && context->melody_index[i].muted) ? NULL : context->scratch_buffer,
                        next_samples
                    );
                }
            }
        }

        /* Generate percussion samples */
        for (i = 0; i < ORG_PERCUSSION_CHANNEL_COUNT; ++i)
        {
            if (context->compat_flags & ORG_COMPAT_CS_PERCUSSION && i >= 6)
            {
                break;
            }

            if (context->percussion_index[i].sound.playing || context->percussion_index[i].sound.silence_timer > 0)
            {
                organya_internal_sound_generate_samples(
                    &context->percussion_index[i].sound,
                    (!(context->compat_flags & ORG_COMPAT_LEGACY_PAUSING) && context->percussion_index[i].muted) ? NULL : context->scratch_buffer,
                    next_samples
                );
            }
        }

        /* Output the final samples */
        p += organya_internal_context_format_samples(context, context->output_format, context->scratch_buffer, p, next_samples);
        samples_done += next_samples;
    }

    return samples_done;
}

/* Sound buffers */
ORG_PRIVATE organya_result organya_internal_sound_init(struct organya_internal_sound *sound, organya_context *context, size_t sample_count)
{
    if (sound == NULL || context == NULL || sample_count < 1)
    {
        return ORG_RESULT_INVALID_ARGS;
    }

    sound->sample_count = sample_count;

    /* Allocate sample buffer */
    sound->data = (org_int8 *)ORG_MALLOC(sound->sample_count);

    if (sound->data == NULL)
    {
        return ORG_RESULT_MEMORY_ERROR;
    }

    sound->context = context;

    /* Initialize sample buffer */
    memset(sound->data, 0, sound->sample_count);
    memset(sound->samples, 0, ORG_MAX_TAPS * sizeof(float));

    sound->position = 0;
    sound->sub_position = 0;
    sound->silence_timer = 0;

    sound->total_samples = 0;

    sound->frequency = 22050;

    sound->volume = 1.0F;
    sound->pan_left = 1.0F;
    sound->pan_right = 1.0F;

    organya_internal_sound_set_frequency(sound, 22050);
    organya_internal_sound_set_volume(sound, 0);
    organya_internal_sound_set_pan(sound, 0);

    sound->volume_left = sound->target_volume_left;
    sound->volume_right = sound->target_volume_right;

    sound->playing = ORG_FALSE;
    sound->looping = ORG_FALSE;
    sound->play_started = ORG_FALSE;

    sound->volume_ticks = 0;
    sound->ring = 0;

    return ORG_RESULT_SUCCESS;
}

ORG_PRIVATE void organya_internal_sound_deinit(struct organya_internal_sound *sound)
{
    if (sound == NULL)
    {
        return;
    }

    sound->playing = ORG_FALSE;
    sound->silence_timer = 0;

    if (sound->data != NULL)
    {
        ORG_FREE(sound->data);
        sound->data = NULL;
    }

    sound->context = NULL;
}

ORG_PRIVATE void organya_internal_sound_set_frequency(struct organya_internal_sound *sound, org_uint32 frequency)
{
    if (sound == NULL || sound->context == NULL)
    {
        return;
    }

    sound->frequency = frequency;
    sound->position_increment = (float)sound->frequency / sound->context->sample_rate;
}

ORG_PRIVATE void organya_internal_sound_set_volume(struct organya_internal_sound *sound, org_int16 volume_db)
{
    if (sound == NULL || sound->context == NULL)
    {
        return;
    }

    if (volume_db < -10000)
    {
        volume_db = -10000;
    }
    else if (volume_db > 0)
    {
        volume_db = 0;
    }

    sound->volume = (float)pow(10.0F, volume_db / 2000.0F);

    sound->target_volume_left = sound->volume * sound->pan_left;
    sound->target_volume_right = sound->volume * sound->pan_right;

    if (sound->total_samples == 0 || sound->context->volume_ramp == 0)
    {
        sound->volume_left = sound->target_volume_left;
        sound->volume_right = sound->target_volume_right;
        sound->volume_ticks = 0;
    }
    else
    {
        sound->volume_ticks = sound->context->volume_ramp;
    }
}

ORG_PRIVATE void organya_internal_sound_set_pan(struct organya_internal_sound *sound, org_int16 pan_db)
{
    if (sound == NULL || sound->context == NULL)
    {
        return;
    }

    if (pan_db < 0)
    {
        if (pan_db < -10000)
        {
            pan_db = -10000;
        }

        sound->pan_left = 1.0F;
        sound->pan_right = (float)pow(10.0F, pan_db / 2000.0F);
    }
    else
    {
        pan_db *= -1;
        if (pan_db < -10000)
        {
            pan_db = -10000;
        }

        sound->pan_left = (float)pow(10.0F, pan_db / 2000.0F);
        sound->pan_right = 1.0F;
    }

    sound->target_volume_left = sound->volume * sound->pan_left;
    sound->target_volume_right = sound->volume * sound->pan_right;

    if (sound->total_samples == 0 || sound->context->volume_ramp == 0)
    {
        sound->volume_left = sound->target_volume_left;
        sound->volume_right = sound->target_volume_right;
        sound->volume_ticks = 0;
    }
    else
    {
        sound->volume_ticks = sound->context->volume_ramp;
    }
}

ORG_PRIVATE void organya_internal_sound_play(struct organya_internal_sound *sound, org_bool loop)
{
    if (sound == NULL || sound->context == NULL || sound->data == NULL)
    {
        return;
    }

    if (!sound->playing)
    {
        sound->position = 0;

        if (sound->silence_timer == 0)
        {
            sound->sub_position = 0;
        }
    }

    if (!sound->playing || sound->play_started)
    {
        sound->looping = loop;
        sound->play_started = (sound->context->compat_flags & ORG_COMPAT_NO_SOUND_LOOP_BUG) ? ORG_TRUE : sound->playing;
    }

    sound->playing = ORG_TRUE;
}

ORG_PRIVATE void organya_internal_sound_stop(struct organya_internal_sound *sound)
{
    if (sound == NULL || sound->context == NULL)
    {
        return;
    }

    if (sound->playing)
    {
        sound->silence_timer = ORG_MAX_TAPS;
        sound->playing = ORG_FALSE;
        sound->play_started = ORG_FALSE;
    }
}

ORG_HOT ORG_PRIVATE void organya_internal_sound_generate_samples(struct organya_internal_sound *sound, float *output, size_t samples)
{
    size_t i;
    org_uint32 j;
    org_int32 margin;
    org_uint32 last_position;
    float sample_mixed;

    if (sound == NULL || sound->context == NULL)
    {
        return;
    }

    for (i = 0; i < samples; ++i)
    {
        if (!sound->playing && sound->silence_timer == 0)
        {
            break;
        }

        if (sound->volume_ticks > 0)
        {
            sound->volume_left += (sound->target_volume_left - sound->volume_left) / (float)sound->volume_ticks;
            sound->volume_right += (sound->target_volume_right - sound->volume_right) / (float)sound->volume_ticks;

            --sound->volume_ticks;
        }

        if (output != NULL)
        {
            /* Interpolate sample with chosen algorithm */
            switch (sound->context->interpolation)
            {
                case ORG_INTERPOLATION_NONE:
                {
                    /* Zero order hold. */
                    margin = sound->ring;

                    sample_mixed = sound->samples[margin];
                    break;
                }
                case ORG_INTERPOLATION_LINEAR:
                {
                    /* Linear interpolation. */
                    float sample_a;
                    float sample_b;

                    margin = sound->ring - 1;

                    sample_a = sound->samples[ORG_MOD_CLAMP(margin,     ORG_MAX_TAPS, 0)];
                    sample_b = sound->samples[ORG_MOD_CLAMP(margin + 1, ORG_MAX_TAPS, 0)];

                    sample_mixed = sample_a + (sample_b - sample_a) * sound->sub_position;
                    break;
                }
                case ORG_INTERPOLATION_CUBIC:
                {
                    /* 4-point, 3rd-order Lagrange interpolation. */
                    /* It should be noted that this specific algorithm produces nearly identical results to DirectSound output, on Windows Vista onwards. */
                    float sample_a, sample_b, sample_c, sample_d;
                    float c0, c1, c2, c3;

                    margin = sound->ring - 2;

                    sample_a = sound->samples[ORG_MOD_CLAMP(margin - 1, ORG_MAX_TAPS, 0)];
                    sample_b = sound->samples[ORG_MOD_CLAMP(margin,     ORG_MAX_TAPS, 0)];
                    sample_c = sound->samples[ORG_MOD_CLAMP(margin + 1, ORG_MAX_TAPS, 0)];
                    sample_d = sound->samples[ORG_MOD_CLAMP(margin + 2, ORG_MAX_TAPS, 0)];

                    c0 = sample_b;
                    c1 = sample_c - 1 / 3.0F * sample_a - 1 / 2.0F * sample_b - 1 / 6.0F * sample_d;
                    c2 = 1 / 2.0F * (sample_a + sample_c) - sample_b;
                    c3 = 1 / 6.0F * (sample_d - sample_a) + 1 / 2.0F * (sample_b - sample_c);

                    sample_mixed = ((c3 * sound->sub_position + c2) * sound->sub_position + c1) * sound->sub_position + c0;
                    break;
                }
                case ORG_INTERPOLATION_SINC:
                {
                    /* Sinc interpolation with a Lanczos window. */
                    /* ORG_LANCZOS_WINDOW can be re-defined before this file is included, to change how many points the algorithm uses. */
                    org_int32 k;
                    float sample_in;
                    float t;
                    float sample_out;

                    double sin_s = sin(ORG_PI * sound->sub_position);
                    double a = ORG_PI * sound->sub_position / ORG_LANCZOS_WINDOW;
                    double sin_a = sin(a);
                    double cos_a = cos(a);

                    margin = sound->ring - ORG_LANCZOS_WINDOW;
                    sample_out = 0;

                    for (k = -ORG_LANCZOS_WINDOW + 1; k <= ORG_LANCZOS_WINDOW; ++k)
                    {
                        org_int32 tap = k + ORG_LANCZOS_WINDOW - 1;
                        double weight = 1.0;

                        sample_in = sound->samples[ORG_MOD_CLAMP(margin + k, ORG_MAX_TAPS, 0)];

                        t = (float)(ORG_PI * (sound->sub_position - k));
                        if (t != 0.0F)
                        {
                            double sin_t = (k & 1) ? -sin_s : sin_s;
                            double sin_window = sin_a * sound->context->sinc_window_cos[tap] - cos_a * sound->context->sinc_window_sin[tap];
                            weight = (sin_t / t) * (sin_window / (t / ORG_LANCZOS_WINDOW));
                        }
                        sample_out = (float)(sample_out + sample_in * weight);
                    }

                    sample_mixed = sample_out;
                    break;
                }
                default:
                {
                    /* ??? */
                    sample_mixed = 0;
                    break;
                }
            }

            /* Write sample */
            output[i * 2 + 0] += (sample_mixed * sound->volume_left);
            output[i * 2 + 1] += (sample_mixed * sound->volume_right);
        }

        /* Increment position */
        last_position = sound->position;

        sound->sub_position += sound->position_increment;
        sound->position += (org_uint32)sound->sub_position;
        sound->sub_position = (float)fmod(sound->sub_position, 1.0F);

        if (sound->position > last_position)
        {
            /* Update ring buffer position and write new sample(s) */
            for (j = 0; j < sound->position - last_position; ++j)
            {
                sound->ring = (sound->ring + 1) % (ORG_MAX_TAPS);

                if (sound->playing)
                {
                    if (sound->looping)
                    {
                        sound->samples[sound->ring] = (float)sound->data[(last_position + j) % sound->sample_count] / (float)(1 << 7);
                    }
                    else
                    {
                        sound->samples[sound->ring] = ((last_position + j) >= sound->sample_count ? 0 : (float)sound->data[(last_position + j)] / (float)(1 << 7));
                    }
                }
                else
                {
                    sound->samples[sound->ring] = 0;
                    if (sound->silence_timer > 0)
                    {
                        --sound->silence_timer;
                    }
                }
            }
        }

        ++sound->total_samples;
        sound->play_started = ORG_TRUE;

        if (sound->playing)
        {
            /* Check if sound reached the end */
            if (sound->position >= sound->sample_count)
            {
                if (sound->looping)
                {
                    /* Make sure position is in range */
                    sound->position %= sound->sample_count;
                }
                else
                {
                    /* Stop playing */
                    sound->playing = ORG_FALSE;
                    sound->silence_timer = ORG_MAX_TAPS;
                    sound->play_started = ORG_FALSE;
                }
            }
        }
        else
        {
            sound->position = 0;
        }
    }
}

#endif /* ORGANYA_IMPLEMENTATION */

/*
Copyright (c) 2024-2026 Strultz

This software is provided 'as-is', without any express or implied
warranty. In no event will the authors be held liable for any damages
arising from the use of this software.

Permission is granted to anyone to use this software for any purpose,
including commercial applications, and to alter it and redistribute it
freely, subject to the following restrictions:

1. The origin of this software must not be misrepresented; you must not
   claim that you wrote the original software. If you use this software
   in a product, an acknowledgment in the product documentation would be
   appreciated but is not required.
2. Altered source versions must be plainly marked as such, and must not be
   misrepresented as being the original software.
3. This notice may not be removed or altered from any source distribution.
*/
