#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <errno.h>

#include <stdbool.h>
#include <string.h>
#include <time.h>
#include <unistd.h>
#include <limits.h>

extern char **environ;
static bool preview, verbose, notify;
#define ACTIVATE "/System/Library/PrivateFrameworks/SystemAdministration.framework/Resources/activateSettings"
#define KEY CFSTR("com.apple.swipescrolldirection")
#define SCROLL_PREFS kCFPreferencesAnyApplication, kCFPreferencesCurrentUser, kCFPreferencesAnyHost

static int run(char *const args[]) {
    pid_t pid;
    int err = posix_spawn(&pid, args[0], NULL, NULL, args, environ);
    if (err) { errno = err; perror(args[0]); return 1; }
    int status;
    while (waitpid(pid, &status, 0) < 0)
        if (errno != EINTR) { perror("waitpid"); return 1; }
    return !WIFEXITED(status) || WEXITSTATUS(status) != 0;
}

static const char *name(bool natural) {
    return natural ? "natural" : "normal";
}

static void report(const char *message, bool error) {
    char path[PATH_MAX];
    const char *log = getenv("SCROLLDIR_LOG");
    if (!log || !*log) {
        const char *home = getenv("HOME");
        if (home && snprintf(path, sizeof path, "%s/Library/Logs/scrolldir.log", home) < (int)sizeof path)
            log = path;
    }
    FILE *file = log ? fopen(log, "a") : NULL;
    if (file) {
        time_t now = time(NULL);
        char stamp[32];
        strftime(stamp, sizeof stamp, "%FT%T", localtime(&now));
        fprintf(file, "%s scrolldir[%d] %s\n", stamp, getpid(), message);
        fclose(file);
    }
    if (verbose || error) fprintf(stderr, "scrolldir: %s\n", message);
    if (notify)
        run((char *[]){"/usr/bin/osascript", "-e", "on run argv", "-e",
            "display notification (item 1 of argv) with title \"scrolldir\"",
            "-e", "end run", "--", (char *)message, NULL});
}

static bool current(void) {
    // Refresh the long-lived watcher's cache after manual overrides.
    if (!CFPreferencesSynchronize(SCROLL_PREFS)) {
        report("Cannot refresh scroll preferences", true);
        exit(1);
    }
    CFTypeRef value = CFPreferencesCopyValue(KEY, SCROLL_PREFS);
    if (!value) return true;
    bool natural = !CFEqual(value, kCFBooleanFalse);
    if (CFGetTypeID(value) == CFNumberGetTypeID()) {
        int n = 1;
        CFNumberGetValue(value, kCFNumberIntType, &n);
        natural = n != 0;
    }
    CFRelease(value);
    return natural;
}

static int apply(bool natural, bool before) {
    char message[100];
    if (before == natural) {
        snprintf(message, sizeof message, "already %s, no change", name(natural));
    } else {
        if (access(ACTIVATE, X_OK)) {
            report("activateSettings unavailable", true);
            return 2;
        }
        CFPreferencesSetValue(KEY, natural ? kCFBooleanTrue : kCFBooleanFalse, SCROLL_PREFS);
        if (!CFPreferencesSynchronize(SCROLL_PREFS)) {
            report("Cannot save scroll direction", true);
            return 1;
        }
        if (run((char *[]){ACTIVATE, "-u", NULL})) {
            report("Saved direction but activateSettings failed", true);
            return 2;
        }
        snprintf(message, sizeof message, "%s -> %s", name(before), name(natural));
    }
    report(message, false);
    return 0;
}

// HID Generic Desktop / Mouse. Filter in IOKit before waking the watcher.
static CFMutableDictionaryRef mouse_match(void) {
    CFMutableDictionaryRef match = IOServiceMatching("IOHIDDevice");
    int ids[] = {1, 2};
    CFStringRef keys[] = {CFSTR("PrimaryUsagePage"), CFSTR("PrimaryUsage")};
    CFMutableDictionaryRef props = CFDictionaryCreateMutable(NULL, 0,
        &kCFTypeDictionaryKeyCallBacks, &kCFTypeDictionaryValueCallBacks);
    for (int i = 0; i < 2; i++) {
        CFNumberRef value = CFNumberCreate(NULL, kCFNumberIntType, &ids[i]);
        CFDictionarySetValue(props, keys[i], value);
        CFRelease(value);
    }
    CFDictionarySetValue(match, CFSTR(kIOPropertyMatchKey), props);
    CFRelease(props);
    return match;
}

static int property(io_service_t device, CFStringRef key) {
    CFTypeRef value = IORegistryEntryCreateCFProperty(device, key, NULL, 0);
    if (!value) return 0;
    int result = 0;
    if (CFGetTypeID(value) == CFNumberGetTypeID())
        CFNumberGetValue(value, kCFNumberIntType, &result);
    else if (CFEqual(value, kCFBooleanTrue))
        result = 1;
    CFRelease(value);
    return result;
}

static bool external_mouse(io_service_t device) {
    // The internal trackpad can report mouse usage with no vendor ID.
    if (property(device, CFSTR("Built-In"))) return false;
    int vendor = property(device, CFSTR("VendorID"));
    return vendor != 0x05ac && vendor != 0x004c; // Apple USB and Bluetooth IDs
}

static void sync_mode(void) {
    static int previous = -1;
    io_iterator_t mice;
    if (IOServiceGetMatchingServices(kIOMainPortDefault, mouse_match(), &mice)
        != KERN_SUCCESS) {
        report("Cannot enumerate mice", true);
        exit(1);
    }
    // Recheck the set so removing one of several mice keeps the override.
    bool connected = false;
    io_service_t mouse;
    while (!connected && (mouse = IOIteratorNext(mice))) {
        connected = external_mouse(mouse);
        IOObjectRelease(mouse);
    }
    IOObjectRelease(mice);
    if (connected == previous) return;
    if (preview) {
        puts(name(!connected));
        fflush(stdout);
    } else if (apply(!connected, current())) {
        exit(1);
    }
    previous = connected;
}

static void drain(io_iterator_t iterator) {
    io_object_t device;
    while ((device = IOIteratorNext(iterator))) IOObjectRelease(device);
}

static void changed(void *unused, io_iterator_t iterator) {
    (void)unused;
    drain(iterator);
    sync_mode();
}

static int watch(void) {
    IONotificationPortRef port = IONotificationPortCreate(kIOMainPortDefault);
    if (!port) return 1;
    CFRunLoopAddSource(CFRunLoopGetCurrent(),
        IONotificationPortGetRunLoopSource(port), kCFRunLoopDefaultMode);
    const char *events[] = {kIOFirstMatchNotification, kIOTerminatedNotification};
    io_iterator_t observers[2];
    for (int i = 0; i < 2; i++) {
        kern_return_t result = IOServiceAddMatchingNotification(port, events[i],
            mouse_match(), changed, NULL, &observers[i]);
        if (result != KERN_SUCCESS) {
            fprintf(stderr, "Cannot observe %s (%x)\n", events[i], result);
            return 1;
        }
        drain(observers[i]); // Arm both notifications before reading initial state.
    }
    sync_mode();
    CFRunLoopRun();
    return 1;
}

int main(int argc, char **argv) {
    const char *mode = NULL;
    for (int i = 1; i < argc; i++) {
        const char *arg = argv[i];
        if (!strcmp(arg, "-v") || !strcmp(arg, "--verbose")) verbose = true;
        else if (!strcmp(arg, "-n") || !strcmp(arg, "--notify")) notify = true;
        else if (!mode) mode = arg;
        else goto usage;
    }
    if (!mode) mode = "toggle";
    preview = !strcmp(mode, "preview");
    if (preview || !strcmp(mode, "watch")) return watch();
    if (!strcmp(mode, "status")) { puts(name(current())); return 0; }
    if (!strcmp(mode, "doctor")) {
        bool missing = access(ACTIVATE, X_OK) != 0;
        printf("scroll direction: %s\nactivateSettings: %s\n",
               name(current()), missing ? "missing" : "ok");
        return missing;
    }
    if (!strcmp(mode, "natural")) return apply(true, current());
    if (!strcmp(mode, "normal") || !strcmp(mode, "reverse")) return apply(false, current());
    if (!strcmp(mode, "toggle")) {
        bool before = current();
        return apply(!before, before);
    }
usage:
    fprintf(stderr, "usage: scrolldir [natural|normal|toggle|status|doctor|watch|preview] [-v] [-n]\n");
    return 2;
}
