/**
 * @file i18n.c
 * @brief Internationalisation initialisation — F3
 */

#define _POSIX_C_SOURCE 200809L
#include "ui/utils/i18n.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/** Languages for which a complete translation is shipped. */
static const char *SUPPORTED_LANGUAGES[] = { "en", "fr", NULL };

static int
is_supported (const char *lang_code)
{
  for (int i = 0; SUPPORTED_LANGUAGES[i] != NULL; i++)
    if (strcmp (lang_code, SUPPORTED_LANGUAGES[i]) == 0)
      return 1;
  return 0;
}

/**
 * @brief Set LC_MESSAGES to the first available non-C locale.
 *
 * When the full locale (e.g. fr_FR.UTF-8) is not installed on the machine,
 * setlocale(LC_ALL,"") fails and the locale stays at "C".  glibc gettext
 * then ignores the LANGUAGE variable.  Forcing LC_MESSAGES to any installed
 * non-C locale (e.g. en_GB.utf8) restores the expected gettext behaviour.
 */
static void
force_noc_locale (void)
{
  /* Common English locales that ship with the base glibc/locales package. */
  static const char *fallbacks[]
      = { "en_US.UTF-8", "en_US.utf8", "en_GB.utf8", "en_AU.utf8",
          "en_CA.utf8",  "en_DK.utf8", "en_AG.utf8", NULL };
  for (int i = 0; fallbacks[i]; i++)
    if (setlocale (LC_MESSAGES, fallbacks[i]) != NULL)
      return;
}

void
init_i18n (const char *locale_dir)
{
  /* --- Determine the requested language from the environment --- *
   * LC_ALL takes precedence over LANG (standard POSIX priority). */
  const char *lc = getenv ("LC_ALL");
  if (!lc || !*lc || strcmp (lc, "C") == 0 || strcmp (lc, "POSIX") == 0)
    lc = getenv ("LANG");

  int lang_specified
      = (lc && *lc && strcmp (lc, "C") != 0 && strcmp (lc, "POSIX") != 0);

  /* Extract the ISO 639-1 two-letter language code (first two chars). */
  char lang_code[3] = { 0 };
  if (lang_specified)
    strncpy (lang_code, lc, 2);

  if (lang_specified && !is_supported (lang_code))
    {
      fprintf (stderr,
               "Warning: language '%s' is not supported. "
               "Starting in English.\n",
               lc);
      /* Force C locale so gettext returns the English source strings. */
      setenv ("LANGUAGE", "en", 1);
      setlocale (LC_ALL, "C");
    }
  else
    {
      if (lang_specified && strcmp (lang_code, "en") != 0)
        {
          /* Set the GNU gettext LANGUAGE variable so catalog lookup works
           * even when the exact system locale (e.g. fr_FR.UTF-8) is not
           * installed on the machine. */
          setenv ("LANGUAGE", lang_code, 1);
        }

      char *result = setlocale (LC_ALL, "");

      /* If setlocale failed (locale not installed), glibc gettext would
       * ignore LANGUAGE because LC_MESSAGES stays at "C".  Force it to
       * any installed non-C locale to restore expected gettext behaviour. */
      if (lang_specified && strcmp (lang_code, "en") != 0
          && (result == NULL || strcmp (result, "C") == 0
              || strcmp (result, "POSIX") == 0))
        force_noc_locale ();
    }

  /* --- Bind the message catalogue --- */
  bindtextdomain ("bridge", locale_dir);
  bind_textdomain_codeset ("bridge", "UTF-8");
  textdomain ("bridge");
}
