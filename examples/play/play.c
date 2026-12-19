#include <stdlib.h>
#include <stdio.h>
#include <string.h>

#define ORGANYA_IMPLEMENTATION
#include "organya.h"

#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"

static organya_context ctx;

void audio_process(ma_device *device, void *output_stream, const void *input_stream, ma_uint32 len)
{
    (void)device;
    (void)input_stream;

    /* Generate len samples into output */
    organya_context_generate_samples(&ctx, (float *)output_stream, len);
}

int main(int argc, char *argv[])
{
    ma_device device;
    ma_device_config config;
    const organya_comments *comments;
    char *last_forward, *last_back, *file_name;
    int key;

    /* Check if args are invalid */
    if (argc < 2)
    {
        printf("Usage: %s <song path> [soundbank path]\n", argv[0]);
        return EXIT_FAILURE;
    }

    /* Setup miniaudio device */
    config = ma_device_config_init(ma_device_type_playback);
    config.playback.pDeviceID = NULL;
    config.playback.format = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate = 0;
    config.dataCallback = audio_process;
    config.pUserData = NULL;

    /* Initialize device */
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS)
    {
        puts("Failed to initialize audio device");
        return EXIT_FAILURE;
    }

    /* Create Organya context */
    if (organya_context_init(&ctx) != ORG_RESULT_SUCCESS)
    {
        puts("Failed to initialize Organya");
        ma_device_uninit(&device);
        return EXIT_FAILURE;
    }

    /* Set properties */
    organya_context_set_sample_rate(&ctx, device.sampleRate);
    organya_context_set_interpolation(&ctx, ORG_INTERPOLATION_CUBIC);
    organya_context_set_volume(&ctx, 1);

    /* Load soundbank from file */
    if (organya_context_load_soundbank_file(&ctx, argc < 3 ? "./default.wdb" :argv[2]) != ORG_RESULT_SUCCESS)
    {
        printf("Failed to load soundbank %s\n", argc < 3 ? "./default.wdb" : argv[2]);
        ma_device_uninit(&device);
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }

    /* Load .org file */
    if (organya_context_load_song_file(&ctx, argv[1]) != ORG_RESULT_SUCCESS)
    {
        printf("Failed to load song %s\n", argv[1]);
        ma_device_uninit(&device);
        organya_context_deinit(&ctx);
        return EXIT_FAILURE;
    }

    /* Start playback */
    organya_context_resume(&ctx);

    /* Start the miniaudio device */
    ma_device_start(&device);

    last_forward = strrchr(argv[1], '/');
    last_back = strrchr(argv[1], '\\');
    file_name = argv[1];
    if (last_forward != NULL && (last_back == NULL || last_forward > last_back))
    {
        file_name = last_forward + 1;
    }
    else if (last_back != NULL)
    {
        file_name = last_back + 1;
    }
    comments = organya_context_get_song_comments(&ctx);

    printf("\nNow playing:\n%s - %s\n%s\n\n%s\n\nType C to close.\n",
        comments->artist[0] ? comments->artist : "Unknown Artist",
        comments->title[0] ? comments->title : file_name,
        comments->version[0] ? comments->version : "Unknown Version",
        comments->text ? comments->text : "No comments"
    );

    do
    {
        key = getchar();
    } while (key != 'C' && key != 'c' && key != EOF);

    ma_device_uninit(&device);
    organya_context_deinit(&ctx);

    return EXIT_SUCCESS;
}
