int main(void) {
    CHECK("smaller size", sizeof(struct Header) == 16,
          "sizeof(struct Header) is %zu, but it should be 16. Order the members from the biggest to the smallest.", sizeof(struct Header));

    struct Header h = {.flags = 3, .timestamp = 1.5, .port = 8080, .length = 512, .kind = 'D'};
    CHECK("members kept", h.flags == 3 && h.timestamp == 1.5 && h.port == 8080 && h.length == 512 && h.kind == 'D',
          "the structure should still have the members flags, timestamp, port, length, and kind");
    return 0;
}
