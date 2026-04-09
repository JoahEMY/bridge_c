/**
 * @file i18n.h
 * @brief Internationalisation (i18n) support — F3
 *
 * Wraps GNU gettext macros and provides init_i18n() which reads LANG / LC_ALL,
 * checks that the requested language is supported, and falls back to English
 * with a warning when it is not.
 *
 * Usage:
 *   - Wrap every user-visible string with _("…").
 *   - Mark strings in static initializers with N_("…"); call _() at print
 * time.
 *   - Call init_i18n(LOCALEDIR) once, as the very first thing in main().
 */

#ifndef I18N_H
#define I18N_H

#include <libintl.h>
#include <locale.h>

/** Translate a string at runtime. */
#define _(str) gettext (str)

/** Mark a string for extraction without translating it (static contexts). */
#define N_(str) str

/**
 * @brief Initialise the i18n subsystem (F3).
 *
 * Reads LC_ALL (priority) then LANG from the environment to determine the
 * requested language.  If the language is not in the supported list the
 * function prints a warning to stderr and falls back to English (locale "C").
 * Calls setlocale / bindtextdomain / textdomain internally.
 *
 * @param locale_dir  Path to the directory that contains compiled .mo files
 *                    (e.g. the build-time LOCALEDIR macro).
 */
void init_i18n (const char *locale_dir);

#endif /* I18N_H */
