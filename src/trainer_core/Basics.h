/** @file Basics.h
 *  @brief The rules a beginner learns first (the course „Doppelkopf von null“, E1 to E5; docs/PLAN_1.4.md section 7,
 *         I1), said in one sentence each: why a card takes a trick, which cards may be played, who plays with whom
 *         as far as the Kreuz-Damen tell. Pure functions on doko_core, without raylib, so that the lessons, the
 *         guided game and the tests use the same words.
 *
 *  The sentences are text keys with their values; the values are keys of names the app reads ("the.CQ" a card with
 *  its article, "suit.4" Trumpf, "seat.2" a seat). The rules are the TSR's (section given in the texts) with the
 *  house rules of the settings: the second Herz-Zehn beats the first, Schweine.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <array>
#include <string>
#include <vector>

namespace trainer
{

/** A sentence that explains something: its text key and the values for it. */
struct WhyT
{
    std::string              m_key;  ///< the text key ("why.trick.ruff" ...)
    std::vector<std::string> m_args; ///< the values ({0}, {1} ...)
};

/** The reasons a trick goes to its card (TSR 5.3.3), from the simplest. */
enum class TrickWhyE
{
    PLAIN_ALL,  ///< a plain suit led, all followed: its highest card
    PLAIN_SOME, ///< a plain suit led, not all followed, nobody trumped: its highest card (discards never win)
    LEAD,       ///< a plain suit led, nobody followed or trumped: the card led
    TRUMP,      ///< trump led: the highest trump
    RUFF,       ///< a plain suit led, one trumped: the trump
    OVERRUFF,   ///< a plain suit led, several trumped: the highest trump
    EQUAL,      ///< the winning card lies twice in the trick: the first one played wins
    DULLE2,     ///< two Herz-Zehnen and the house rule: the second wins
    SWINE       ///< house rule Schweine: the Karo-Ass in force is the highest trump
};

/** @brief Why a full trick goes to its winning card.
 *  @param[in] cards the four cards in the order they were played
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the second Herz-Zehn, the Schweine in force)
 *  @param[out] winner the position of the winning card, 0 to 3 (doko::trickWinner())
 *  @return the reason
 */
TrickWhyE trickReason( const std::array<doko::Card, doko::PlayerCount> &cards, doko::GameTypeE type,
                       const doko::RulesT &rules, int &winner );

/** @brief The sentence for a full trick: "Den Stich macht die Kreuz-Dame: …".
 *  @param[in] cards the four cards in the order they were played
 *  @param[in] type the kind of game
 *  @param[in] rules the settings
 *  @return the key "why.trick.…" with {0} the winning card ("the.CQ"), {1} the group led ("suit.0" … "suit.4"),
 *          {2} the card led ("the.SA")
 */
WhyT trickWhy( const std::array<doko::Card, doko::PlayerCount> &cards, doko::GameTypeE type,
               const doko::RulesT &rules );

/** @brief Which cards may be played now and why, in one sentence (TSR 5.2.2, 5.2.3).
 *  @param[in] hand the cards in the hand
 *  @param[in] led the first card of the trick, or nullptr when the player leads
 *  @param[in] type the kind of game
 *  @return "why.follow.lead" (any card), "why.follow.must" ({0} the card led, {1} the group to follow) or
 *          "why.follow.free" / "why.follow.free_trump" ({0} the card led, {1} the group)
 */
WhyT followWhy( const std::vector<doko::Card> &hand, const doko::Card *led, doko::GameTypeE type );

/** @brief Sorts cards as a hand is sorted on the screen: trumps first, the highest first, then Kreuz, Pik, Herz,
 *         Karo, each from the Ass down.
 *  @param[in] cards the cards
 *  @param[in] type the kind of game
 *  @return them sorted
 */
std::vector<doko::Card> sortHand( std::vector<doko::Card> cards, doko::GameTypeE type );

/** What the Kreuz-Damen tell a player about his partner in a normal game (TSR 2.4.4, 5.5.1). */
struct QueensT
{
    bool             m_re      = false; ///< the player holds a Kreuz-Dame: he is Re
    std::vector<int> m_shown;           ///< the other seats that have played a Kreuz-Dame, in the order they did
    int              m_partner = -1;    ///< the partner when the Kreuz-Damen make him sure, else -1 (still open)
};

/** @brief What the Kreuz-Damen tell seat 0 after some tricks: its party from its hand, its partner once enough
 *         Kreuz-Damen have fallen (a Re player: the one who played the other; a Kontra player: the one left when both
 *         have fallen). Announcements and other signs are not looked at.
 *  @param[in] hand the hand seat 0 was dealt
 *  @param[in] tricks the tricks played so far
 *  @return what is sure
 */
QueensT queensTell( const std::vector<doko::Card> &hand, const std::vector<doko::TrickT> &tricks );

} // namespace trainer
