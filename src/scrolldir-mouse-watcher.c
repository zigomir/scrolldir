#include <CoreFoundation/CoreFoundation.h>
#include <IOKit/IOKitLib.h>
#include <spawn.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <errno.h>

extern char **environ;
static char *script;

// Match the Bluetooth MX Master 3S without opening any input devices.
static CFMutableDictionaryRef mx(void) {
    CFMutableDictionaryRef match = IOServiceMatching("IOHIDDevice");
    int ids[] = {0x046d, 0xb034};
    CFStringRef keys[] = {CFSTR("VendorID"), CFSTR("ProductID")};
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

static void sync_mode(void) {
    static int previous = -1;
    io_service_t mouse = IOServiceGetMatchingService(kIOMainPortDefault, mx());
    int connected = mouse != IO_OBJECT_NULL;
    if (mouse) IOObjectRelease(mouse);
    if (connected == previous) return;
    char *mode = connected ? "normal" : "natural";
    if (script) {
        pid_t pid;
        char *args[] = {script, mode, NULL};
        int err = posix_spawn(&pid, script, NULL, NULL, args, environ);
        if (err) { errno = err; perror(script); exit(1); }
        int status;
        while (waitpid(pid, &status, 0) < 0)
            if (errno != EINTR) { perror("waitpid"); exit(1); }
        if (status != 0) exit(1);
    } else {
        puts(mode);
        fflush(stdout);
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

int main(int argc, char **argv) {
    if (argc > 2) return 2;
    script = argv[1]; // No argument previews transitions.
    IONotificationPortRef port = IONotificationPortCreate(kIOMainPortDefault);
    if (!port) return 1;
    CFRunLoopAddSource(CFRunLoopGetCurrent(),
        IONotificationPortGetRunLoopSource(port), kCFRunLoopDefaultMode);
    const char *events[] = {kIOFirstMatchNotification, kIOTerminatedNotification};
    io_iterator_t observers[2];
    for (int i = 0; i < 2; i++) {
        kern_return_t result = IOServiceAddMatchingNotification(port, events[i],
            mx(), changed, NULL, &observers[i]);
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
