/**
 * @file type.h
 * @brief Basic enumerations and types for the Bridge game.
 */

#ifndef TYPE_H
#define TYPE_H

#include <stdbool.h>

/** @brief if the bid has been countered, overcountered or nothing */
typedef enum countered_state
{
  UNCOUNTERED = 1,
  COUNTERED = 2,
  OVERCOUNTERED = 4
} countered_state_t;

/** @brief Card values from Two to Ace. */
typedef enum value
{
  TWO = 2,
  THREE,
  FOUR,
  FIVE,
  SIX,
  SEVEN,
  EIGHT,
  NINE,
  TEN,
  JACK,
  QUEEN,
  KING,
  ACE
} value_t;

/** @brief Cardinal directions for players and positions. */
typedef enum direction
{
  NORTH,
  EAST,
  SOUTH,
  WEST
} direction_t;

/** @brief Card suits and contract trump colors. */
typedef enum color
{
  CLUB,
  DIAMOND,
  HEART,
  SPADE,
  NO_TRUMP /** Only used for bidding and trump, not for individual cards. */
} color_t;

/**
 * @enum vulnerability_t
 * @brief Vulnerability state for the current deal (F24).
 */
typedef enum vulnerability
{
  VULN_NONE, /** Neither side vulnerable. */
  VULN_NS,   /** North-South vulnerable. */
  VULN_EW,   /** East-West vulnerable. */
  VULN_ALL   /** Both sides vulnerable. */
} vulnerability_t;

/**
 * @enum ai_mode_t
 * @brief Algorithm used by the AI (F23)
 */
typedef enum ai_mode
{
  AI_RANDOM,
  AI_EXPECTIMINIMAX,
  AI_PIMC
} ai_mode_t;

/**
 * @enum bid_type_t
 * @brief Type of bid action relative to the auction.
 */
typedef enum bid_type
{
  BID_PASS,
  BID_CALL,
  BID_DOUBLE,
  BID_REDOUBLE
} bid_type_t;

/**
 * @enum game_phase_t
 * @brief Current phase of the game (F24).
 */
typedef enum game_phase
{
  PHASE_BIDDING, /** Auction phase. */
  PHASE_PLAY,    /** Play phase: cards being played. */
  PHASE_FINISHED /** All 13 tricks played. */
} game_phase_t;

#endif /* TYPE_H */