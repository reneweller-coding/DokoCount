/** @file Rules.h
 *  @brief The settings of a round and the order of the cards: trumps, following suit, who takes a trick.
 *
 *  After the tournament rules of the Deutscher Doppelkopf-Verband (TSR, Stand 21.02.2026); the section numbers
 *  are given where a rule is used. Unlike the TSR this program plays without nines unless asked for.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Card.h"

#include <array>
#include <vector>

namespace doko
{

constexpr int PlayerCount = 4; ///< the players of one game (TSR 2.1.1)

/** The settings of a round. The defaults are Rene's house rules: no nines, the second Herz-Zehn beats the first,
 *  Schweine that may stay hidden until played; tournament() gives the TSR. */
struct RulesT
{
    bool m_nines               = false; ///< play with the nines (48 cards, 12 tricks) instead of 40 cards, 10 tricks
    bool m_secondTenBeatsFirst = true;  ///< house rule: the second Herz-Zehn beats the first (TSR 5.3.3: it does not)
    bool m_specialPoints       = true;  ///< Fuchs, Doppelkopf, Karlchen, gegen die Alten (TSR 7.2.3)
    bool m_swines              = true;  ///< house rule: both Karo-Asse in one hand are Schweine, the highest trumps
    bool m_swinesCovert        = true;  ///< the Schweine may stay hidden until the first is played (else: before trick 1)
    bool m_karlchenCaught      = false; ///< house rule: a Kreuz-Bube lost to the other party in the last trick is a point
    bool m_hyper               = false; ///< house rule: both Karo-Könige in one hand beat the Schweine (needs m_swines)
    bool m_duty                = false; ///< house rule: a Pflichtsolo for each player every 24 games of a free list
    bool m_poverty             = false; ///< house rule Armut: a hand with few trumps may hand them over (PovertyTrumps)
    bool m_swinesLive          = false; ///< set by the game, not a setting: the Schweine are in force now
    bool m_hyperLive           = false; ///< set by the game, not a setting: the Hyperschweine are in force now

    /** @brief The tournament rules of the TSR (without nines, as this program plays): first Herz-Zehn wins, no
     *         Schweine.
     *  @return the settings
     */
    static RulesT tournament()
    {
        RulesT r;
        r.m_secondTenBeatsFirst = false;
        r.m_swines              = false;
        return r;
    }

    /** @brief The cards each player is dealt.
     *  @return 12 with nines, 10 without
     */
    int handSize() const { return m_nines ? 12 : 10; }

    /** @brief The tricks of a game.
     *  @return the same as handSize()
     */
    int trickCount() const { return handSize(); }
};

/** The kinds of game and their trumps (TSR 2.3.3 to 2.3.7). */
enum class GameTypeE : std::uint8_t
{
    NORMAL,        ///< Normalspiel; also the wedding and the Karo solo, which have the same trumps
    SOLO_CLUBS,    ///< Farbsolo Kreuz
    SOLO_SPADES,   ///< Farbsolo Pik
    SOLO_HEARTS,   ///< Farbsolo Herz
    SOLO_DIAMONDS, ///< Farbsolo Karo (the same trumps as NORMAL)
    SOLO_QUEENS,   ///< Damensolo
    SOLO_JACKS,    ///< Bubensolo
    SOLO_ACES      ///< Fleischloser, no trumps
};

constexpr int PovertyTrumps = 3; ///< house rule Armut: at most this many trumps, the Karo-Asse among them

constexpr int TrumpGroup = 4; ///< the group of the trumps in followGroup(); the suits are 0 to 3

/** @brief Whether a card is a trump.
 *  @param[in] card the card
 *  @param[in] type the kind of game
 *  @return true for a trump
 */
bool isTrump( Card card, GameTypeE type );

/** @brief Which cards must follow a card: its suit, or TrumpGroup for a trump (TSR 5.2.2).
 *  @param[in] card the card
 *  @param[in] type the kind of game
 *  @return 0 to 3 for the plain suits (SuitE), TrumpGroup for the trumps
 */
int followGroup( Card card, GameTypeE type );

/** @brief The strength of a card inside its group: higher beats lower (TSR 2.3.4 to 2.3.7).
 *  @param[in] card the card
 *  @param[in] type the kind of game
 *  @return a number that only compares cards of the same followGroup()
 */
int strength( Card card, GameTypeE type );

/** @brief Whether a card played later takes the trick from the best card so far (TSR 5.3.3).
 *  @param[in] later the card played later
 *  @param[in] best the best card of the trick so far
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the second Herz-Zehn)
 *  @return true when later is now the best card
 */
bool beats( Card later, Card best, GameTypeE type, const RulesT &rules );

/** @brief Who takes a trick (TSR 5.3.3).
 *  @param[in] cards the four cards in the order they were played
 *  @param[in] type the kind of game
 *  @param[in] rules the settings
 *  @return the position of the winning card in cards, 0 to 3
 */
int trickWinner( const std::array<Card, PlayerCount> &cards, GameTypeE type, const RulesT &rules );

/** @brief The cards of a hand that may be played (TSR 5.2.2, 5.2.3).
 *  @param[in] hand the cards in the hand
 *  @param[in] led the first card of the trick, or nullptr when the player leads
 *  @param[in] type the kind of game
 *  @return the allowed cards, in the order of the hand (copies included)
 */
std::vector<Card> legalCards( const std::vector<Card> &hand, const Card *led, GameTypeE type );

/** @brief Whether a card may be played.
 *  @param[in] hand the cards in the hand
 *  @param[in] card the card to play
 *  @param[in] led the first card of the trick, or nullptr when the player leads
 *  @param[in] type the kind of game
 *  @return true when the card is in the hand and following suit allows it
 */
bool mayPlay( const std::vector<Card> &hand, Card card, const Card *led, GameTypeE type );

/** @brief How many cards of a group the deck holds (26 trumps with nines in a normal game, 24 without).
 *  @param[in] group a suit 0 to 3 or TrumpGroup
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the nines)
 *  @return the number of cards
 */
int groupSize( int group, GameTypeE type, const RulesT &rules );

/** @brief The trumps from the highest to the lowest, each kind once (the deck has two of each).
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the nines)
 *  @return the order; empty for the Fleischloser
 */
std::vector<Card> trumpOrder( GameTypeE type, const RulesT &rules );

} // namespace doko
