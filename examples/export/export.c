#include <stdlib.h>
#include <stdio.h>

#define ORGANYA_IMPLEMENTATION
#include "organya.h"

#define SAMPLE_RATE 44100

static void file_write_u16(FILE *file, org_uint16 value)
{
    fputc(value & 0xFF, file);
    fputc((value >> 8) & 0xFF, file);
}

static void file_write_u32(FILE *file, org_uint32 value)
{
    fputc(value & 0xFF, file);
    fputc((value >> 8) & 0xFF, file);
    fputc((value >> 16) & 0xFF, file);
    fputc((value >> 24) & 0xFF, file);
}

int main(int argc, char *argv[])
{
    FILE *file;
    organya_context ctx;
    org_uint32 num_samples;
    org_uint32 stream_size;
    org_uint32 to_do;
    float buffer[0x100 * 2];

    /* Check if args are invalid */
    if (argc < 2)
    {
        printf("Usage: %s <song path> [soundbank path] [output path]\n", argv[0]);
        return EXIT_FAILURE;
    }

    /* Create Organya context */
    if (organya_context_init(&ctx) != ORG_RESULT_SUCCESS)
    {
        puts("Failed to initialize Organya");
        return EXIT_FAILURE;
    }

    /* Set properties */
    organya_context_set_sample_rate(&ctx, SAMPLE_RATE);
    organya_context_set_interpolation(&ctx, ORG_INTERPOLATION_CUBIC);
    organya_context_set_volume(&ctx, 1);

    /* Load soundbank from file */
    if (organya_context_load_soundbank_file(&ctx, argc < 3 ? "./default.wdb" : argv[2]) != ORG_RESULT_SUCCESS)
    {
        printf("Failed to load soundbank %s\n", argc < 3 ? "./default.wdb" : argv[2]);
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }

    /* Load .org file */
    if (organya_context_load_song_file(&ctx, argv[1]) != ORG_RESULT_SUCCESS)
    {
        printf("Failed to load song %s\n", argv[1]);
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }

    /* Get number of samples */
    num_samples = organya_context_get_playback_length(&ctx, 1);
    if (num_samples > (0xFFFFFFFF - 50) / (sizeof(float) * 2))
    {
        puts("Song is too long to export");
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }
    stream_size = sizeof(float) * num_samples * 2;

    printf("Exporting to file %s\n", argc < 4 ? "./out.wav" : argv[3]);

    file = fopen(argc < 4 ? "./out.wav" : argv[3], "wb");
    if (file == NULL)
    {
        puts("Failed to open file");
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }

    /* Write .wav header */
    file_write_u32(file, 0x46464952); /* "RIFF" */
    file_write_u32(file, 50 + stream_size); /* "RIFF" length */
    file_write_u32(file, 0x45564157); /* "WAVE" */
    file_write_u32(file, 0x20746D66); /* "fmt " */
    file_write_u32(file, 0x12); /* "fmt " length */
    file_write_u16(file, 3); /* Floating-point PCM format */
    file_write_u16(file, 2); /* 2 channels for stereo */
    file_write_u32(file, SAMPLE_RATE); /* Samples per second */
    file_write_u32(file, SAMPLE_RATE * sizeof(float) * 2); /* Bytes per second */
    file_write_u16(file, 8); /* Bytes per sample */
    file_write_u16(file, 32); /* Bits per sample */
    file_write_u16(file, 0); /* Extension size */
    file_write_u32(file, 0x74636166); /* "fact" */
    file_write_u32(file, 4); /* "fact" length */
    file_write_u32(file, num_samples); /* Samples per channel */
    file_write_u32(file, 0x61746164); /* "data" */
    file_write_u32(file, stream_size); /* "data" length */

    /* Start playback */
    organya_context_resume(&ctx);

    /* Generate samples */
    while (num_samples > 0)
    {
        to_do = num_samples < 0x100 ? num_samples : 0x100;
        organya_context_generate_samples(&ctx, buffer, to_do);
        fwrite(buffer, sizeof(float), to_do * 2, file);
        num_samples -= to_do;
    }

    fclose(file);
    organya_context_deinit(&ctx);

    return EXIT_SUCCESS;
}
