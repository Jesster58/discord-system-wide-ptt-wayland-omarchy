#include <X11/Xlib.h>
#include <X11/extensions/XTest.h>
#include <errno.h>
#include <fcntl.h>
#include <libevdev/libevdev.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static volatile sig_atomic_t stopping = 0;

static void stop(int) {
    stopping = 1;
}

static void usage(const char *program) {
    fprintf(stderr,
            "Usage: %s --device PATH [--evdev-key KEY_F13] [--x-keycode 191] [--verbose]\n",
            program);
}

int main(int argc, char **argv) {
    const char *device_path = nullptr;
    const char *evdev_key_name = "KEY_F13";
    int x_keycode = -1;
    bool verbose = false;

    for (int i = 1; i < argc; ++i) {
        if (!strcmp(argv[i], "--device") && ++i < argc)
            device_path = argv[i];
        else if (!strcmp(argv[i], "--evdev-key") && ++i < argc)
            evdev_key_name = argv[i];
        else if (!strcmp(argv[i], "--x-keycode") && ++i < argc)
            x_keycode = atoi(argv[i]);
        else if (!strcmp(argv[i], "--verbose"))
            verbose = true;
        else {
            usage(argv[0]);
            return 2;
        }
    }

    if (!device_path) {
        usage(argv[0]);
        return 2;
    }

    const int evdev_keycode = libevdev_event_code_from_name(EV_KEY, evdev_key_name);
    if (evdev_keycode < 0) {
        fprintf(stderr, "Unknown evdev key: %s\n", evdev_key_name);
        return 2;
    }

    // Xwayland's evdev keyboard driver adds 8 to Linux evdev scan codes.
    if (x_keycode < 0)
        x_keycode = evdev_keycode + 8;
    if (x_keycode < 8 || x_keycode > 255) {
        fprintf(stderr, "X keycode must be between 8 and 255\n");
        return 2;
    }

    const int fd = open(device_path, O_RDONLY | O_CLOEXEC);
    if (fd < 0) {
        perror("Cannot open input device");
        return 1;
    }

    libevdev *device = nullptr;
    int rc = libevdev_new_from_fd(fd, &device);
    if (rc < 0) {
        fprintf(stderr, "Cannot initialize libevdev: %s\n", strerror(-rc));
        close(fd);
        return 1;
    }
    if (!libevdev_has_event_code(device, EV_KEY, evdev_keycode)) {
        fprintf(stderr, "%s does not emit %s\n", device_path, evdev_key_name);
        libevdev_free(device);
        close(fd);
        return 1;
    }

    Display *display = XOpenDisplay(nullptr);
    if (!display) {
        const char *display_name = getenv("DISPLAY");
        fprintf(stderr, "Cannot open X display %s\n", display_name ? display_name : "(unset)");
        libevdev_free(device);
        close(fd);
        return 1;
    }

    int event_base, error_base, major, minor;
    if (!XTestQueryExtension(display, &event_base, &error_base, &major, &minor)) {
        fprintf(stderr, "XTEST is unavailable on the X display\n");
        XCloseDisplay(display);
        libevdev_free(device);
        close(fd);
        return 1;
    }

    struct sigaction action = {};
    action.sa_handler = stop;
    sigemptyset(&action.sa_mask);
    sigaction(SIGINT, &action, nullptr);
    sigaction(SIGTERM, &action, nullptr);

    fprintf(stderr, "Listening to %s for %s; injecting X keycode %d\n",
            libevdev_get_name(device), evdev_key_name, x_keycode);

    bool pressed = false;
    while (!stopping) {
        input_event event = {};
        rc = libevdev_next_event(device, LIBEVDEV_READ_FLAG_NORMAL, &event);
        if (rc == -EINTR)
            continue;
        if (rc != LIBEVDEV_READ_STATUS_SUCCESS)
            continue;
        if (event.type != EV_KEY || event.code != evdev_keycode || event.value == 2)
            continue;

        pressed = event.value == 1;
        if (verbose)
            fprintf(stderr, "%s\n", pressed ? "down" : "up");
        XTestFakeKeyEvent(display, x_keycode, pressed, CurrentTime);
        XFlush(display);
    }

    if (pressed) {
        XTestFakeKeyEvent(display, x_keycode, False, CurrentTime);
        XFlush(display);
    }
    XCloseDisplay(display);
    libevdev_free(device);
    close(fd);
    return 0;
}
