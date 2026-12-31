/* SPDX-License-Identifier: GPL-3.0-or-later */
/**
 * @file test_kgui_dtext.c
 * @brief Host tests of the words of an app's details (kgui_dtext.h).
 */
#include <stdint.h>
#include <string.h>

#include "unity.h"

#include "kode_defs.h"

#include "kgui_dtext.h"

#define KB 1024U            /**< Bytes in a KB. */
#define MB (1024U * 1024U)  /**< Bytes in a MB. */

void setUp(void)
{
}

void tearDown(void)
{
}

void test_dtext_size_kb_and_mb(void)
{
    char out[KGUI_DTEXT_SIZE_MAX];

    kgui_dtext_size(812U * KB, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("812 KB", out);
    kgui_dtext_size((1U * MB) + (MB / 10U), out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1.1 MB", out);
    kgui_dtext_size(3U * MB, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("3.0 MB", out);
}

void test_dtext_size_edges(void)
{
    char out[KGUI_DTEXT_SIZE_MAX];

    kgui_dtext_size(0U, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);
    kgui_dtext_size(100U, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1 KB", out);
    /* 1023.5 KB and more rounds to a megabyte, never to "1024 KB". */
    kgui_dtext_size(MB - 1U, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1.0 MB", out);
    kgui_dtext_size(4000U * KB, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("3.9 MB", out);
}

void test_dtext_size_limits(void)
{
    char out[KGUI_DTEXT_SIZE_MAX];

    kgui_dtext_size(1023U * KB, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1023 KB", out);
    kgui_dtext_size(1U * MB, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1.0 MB", out);
    kgui_dtext_size(UINT32_MAX, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("4096.0 MB", out);
}

void test_dtext_null_and_empty_buffers(void)
{
    char out[4] = { 'x', 'x', 'x', 'x' };

    kgui_dtext_size(1U * MB, NULL, 0U);
    kgui_dtext_meta("games", "1.0", "1 KB", NULL, 0U);
    kgui_dtext_size(1U * MB, out, 0U);
    TEST_ASSERT_EQUAL_CHAR('x', out[0]);
    kgui_dtext_meta("games", "1.0", "1 KB", out, 0U);
    TEST_ASSERT_EQUAL_CHAR('x', out[0]);
}

void test_dtext_meta_longest_fits(void)
{
    char out[KGUI_DTEXT_META_MAX];

    kgui_dtext_meta("abcdefghijklmno", "123456789012345", "4096.0 MB", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Abcdefghijklmno \xC2\xB7 123456789012345 \xC2\xB7 4096.0 MB", out);
    TEST_ASSERT_LESS_THAN_UINT32(sizeof(out), strlen(out));
}

void test_dtext_meta_parts(void)
{
    char out[KGUI_DTEXT_META_MAX];

    kgui_dtext_meta("tools", "0.0.10", "2.8 MB", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Tools \xC2\xB7 0.0.10 \xC2\xB7 2.8 MB", out);
    kgui_dtext_meta("games", "v1.2.0", "812 KB", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Games \xC2\xB7 1.2.0 \xC2\xB7 812 KB", out);
    kgui_dtext_meta("", "1.0", "", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1.0", out);
    kgui_dtext_meta("games", NULL, "3 KB", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Games \xC2\xB7 3 KB", out);
    kgui_dtext_meta(NULL, "", NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_dtext_meta_version_has_no_leading_zeros(void)
{
    char out[KGUI_DTEXT_META_MAX];

    kgui_dtext_meta(NULL, "00.07.05", NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("0.7.5", out);
    kgui_dtext_meta(NULL, "V10.00.100", NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("10.0.100", out);
    kgui_dtext_meta(NULL, "0.1.0", NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("0.1.0", out);
}

/* The category is the folder's title, said as it comes: the short word for a
 * long one is the title's own (test_kgui_titles measures them). */
void test_dtext_meta_says_the_title_as_it_comes(void)
{
    char out[KGUI_DTEXT_META_MAX];

    kgui_dtext_meta("Comms", "0.7.5", "1.3 MB", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Comms \xC2\xB7 0.7.5 \xC2\xB7 1.3 MB", out);
    kgui_dtext_meta("comms", NULL, NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Comms", out);
    kgui_dtext_meta("Communications", "1.0", NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Communications \xC2\xB7 1.0", out);
}

void test_dtext_meta_fits_a_small_buffer(void)
{
    char out[8];

    kgui_dtext_meta("games", "1.2.3.4.5.6", "1 KB", out, sizeof(out));
    TEST_ASSERT_LESS_THAN_UINT32(sizeof(out), strlen(out));
}

/* Ten pixels a byte: enough to tell a line that fits from one that does not. */
static int32_t ten_px(const char *text)
{
    return (int32_t)(10U * strlen(text));
}

void test_dtext_meta_fit_drops_the_category_first(void)
{
    char out[KGUI_DTEXT_META_MAX];

    kgui_dtext_meta_fit("Games", "1.0", "2 KB", &ten_px, 350, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Games \xC2\xB7 1.0 \xC2\xB7 2 KB", out);
    kgui_dtext_meta_fit("Productivity", "1.10.12", "12.5 MB", &ten_px, 200, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("1.10.12 \xC2\xB7 12.5 MB", out);
}

void test_dtext_name_and_words_never_pass_four_lines(void)
{
    for ( int32_t name = 1; KGUI_DTEXT_NAME_LINES >= name; ++name )
    {
        TEST_ASSERT_TRUE(KGUI_DTEXT_LINES >= (name + kgui_dtext_words_lines(name)));
    }
    TEST_ASSERT_EQUAL_INT32(3, kgui_dtext_words_lines(1));
    TEST_ASSERT_EQUAL_INT32(2, kgui_dtext_words_lines(2));
}

void test_dtext_remove_end_reads_what_went(void)
{
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_GONE, kgui_dtext_remove_end((uint8_t)KODE_OK, true, 3U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_GONE, kgui_dtext_remove_end((uint8_t)KODE_ERROR, false, 0U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_PART, kgui_dtext_remove_end((uint8_t)KODE_IO_ERROR, true, 0U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_PART, kgui_dtext_remove_end((uint8_t)KODE_IO_ERROR, false, 1U));
    /* The files were not looked at, and the image had already gone. */
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_PART, kgui_dtext_remove_end((uint8_t)KODE_DENIED, true, 0U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_PART, kgui_dtext_remove_end((uint8_t)KODE_TIMEOUT, true, 0U));
    /* The directory could not be written: the app is where it was. */
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_FAILED, kgui_dtext_remove_end((uint8_t)KODE_IO_ERROR, false, 0U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_FAILED, kgui_dtext_remove_end((uint8_t)KODE_TIMEOUT, false, 0U));
    TEST_ASSERT_EQUAL_INT(KGUI_REMOVE_BUSY, kgui_dtext_remove_end((uint8_t)KODE_DENIED, false, 0U));
}

void test_dtext_name_reads_as_a_name(void)
{
    char out[16];

    kgui_dtext_name("rebound.bin", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Rebound", out);
    kgui_dtext_name("kody_fight", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Kody fight", out);
    kgui_dtext_name("--a-_-b c__", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("A b c", out);
    kgui_dtext_name("Snake", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("Snake", out);
    kgui_dtext_name("3d-view", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("3d view", out);
    kgui_dtext_name("a_name_longer_than_it", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("A name longer t", out);
    kgui_dtext_name(NULL, out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);
    kgui_dtext_name("___", out, sizeof(out));
    TEST_ASSERT_EQUAL_STRING("", out);
}

void test_dtext_internal_leaves_a_written_name_alone(void)
{
    TEST_ASSERT_TRUE(kgui_dtext_internal("kode_compass"));
    TEST_ASSERT_TRUE(kgui_dtext_internal("rebound.bin"));
    TEST_ASSERT_FALSE(kgui_dtext_internal("X-Ray"));
    TEST_ASSERT_FALSE(kgui_dtext_internal("kody fight"));
    TEST_ASSERT_FALSE(kgui_dtext_internal(""));
    TEST_ASSERT_FALSE(kgui_dtext_internal(NULL));
}

void test_dtext_remove_end_of_a_whole_erase_has_no_hint(void)
{
    TEST_ASSERT_NULL(kgui_dtext_remove_hint(KGUI_REMOVE_GONE));
    TEST_ASSERT_NULL(kgui_dtext_remove_line(KGUI_REMOVE_GONE));
}

void test_dtext_remove_end_says_what_went_wrong(void)
{
    char title[KGUI_DTEXT_TITLE_MAX];

    kgui_dtext_remove_title(KGUI_REMOVE_GONE, "Chess", title, sizeof(title));
    TEST_ASSERT_EQUAL_STRING("Chess deleted", title);
    kgui_dtext_remove_title(KGUI_REMOVE_PART, "Chess", title, sizeof(title));
    TEST_ASSERT_EQUAL_STRING("Couldn't delete all of Chess", title);
    kgui_dtext_remove_title(KGUI_REMOVE_BUSY, "Chess", title, sizeof(title));
    TEST_ASSERT_EQUAL_STRING("Couldn't delete Chess", title);
    kgui_dtext_remove_title(KGUI_REMOVE_FAILED, "Chess", title, sizeof(title));
    TEST_ASSERT_EQUAL_STRING("Couldn't delete Chess", title);
    TEST_ASSERT_EQUAL_STRING("Some files are left.", kgui_dtext_remove_line(KGUI_REMOVE_PART));
    TEST_ASSERT_EQUAL_STRING("Busy. Try again.", kgui_dtext_remove_line(KGUI_REMOVE_BUSY));
    TEST_ASSERT_NULL(kgui_dtext_remove_line(KGUI_REMOVE_FAILED));
    TEST_ASSERT_EQUAL_STRING("Couldn't delete it all", kgui_dtext_remove_hint(KGUI_REMOVE_PART));
    TEST_ASSERT_EQUAL_STRING("Busy. Try again", kgui_dtext_remove_hint(KGUI_REMOVE_BUSY));
    TEST_ASSERT_EQUAL_STRING("Couldn't delete it", kgui_dtext_remove_hint(KGUI_REMOVE_FAILED));
}

int main(void)
{
    UNITY_BEGIN();
    RUN_TEST(test_dtext_size_kb_and_mb);
    RUN_TEST(test_dtext_size_edges);
    RUN_TEST(test_dtext_size_limits);
    RUN_TEST(test_dtext_null_and_empty_buffers);
    RUN_TEST(test_dtext_meta_longest_fits);
    RUN_TEST(test_dtext_meta_parts);
    RUN_TEST(test_dtext_meta_version_has_no_leading_zeros);
    RUN_TEST(test_dtext_meta_says_the_title_as_it_comes);
    RUN_TEST(test_dtext_meta_fits_a_small_buffer);
    RUN_TEST(test_dtext_meta_fit_drops_the_category_first);
    RUN_TEST(test_dtext_name_and_words_never_pass_four_lines);
    RUN_TEST(test_dtext_remove_end_reads_what_went);
    RUN_TEST(test_dtext_name_reads_as_a_name);
    RUN_TEST(test_dtext_internal_leaves_a_written_name_alone);
    RUN_TEST(test_dtext_remove_end_of_a_whole_erase_has_no_hint);
    RUN_TEST(test_dtext_remove_end_says_what_went_wrong);
    return UNITY_END();
}
