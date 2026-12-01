int main(void) {
    struct student all[3] = {{"Dana", 72}, {"Omer", 55}, {"Noa", 60}};
    int found = -1;
    struct student *got = passing(all, 3, 60, &found);
    int ok = got != NULL && found == 2 && strcmp(got[0].name, "Dana") == 0 && got[0].score == 72 &&
             strcmp(got[1].name, "Noa") == 0 && got[1].score == 60;
    CHECK("some pass", ok, "should give Dana (72) and Noa (60) with found = 2, but found is %d", found);

    if (got != NULL) {
        strcpy(all[0].name, "Changed");
        all[0].score = 0;
        CHECK("the copy is separate", strcmp(got[0].name, "Dana") == 0 && got[0].score == 72,
              "the returned array changed when the original did, so it is not a copy");
        free(got);
    } else {
        CHECK("the copy is separate", 0, "returned NULL although two students pass");
    }

    found = -1;
    got = passing(all, 3, 100, &found);
    CHECK("nobody passes", got == NULL && found == 0, "should return NULL with found = 0, but found is %d", found);
    free(got);
    return 0;
}
