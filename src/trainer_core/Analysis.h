/** @file Analysis.h
 *  @brief The review of a game the player played himself: each of his cards judged by the strong bot from what he
 *         could know then, the costly ones marked and, where a simple rule explains it, given a reason.
 *  @author DokoCount
 */
#pragma once

#include "trainer_core/Explain.h"

#include "doko_core/Game.h"

#include <string>
#include <vector>

namespace trainer
{

/** One of the player's cards that cost something. */
struct ReviewMoveT
{
    int         m_trick  = 0;      ///< the trick, 0 for the first
    int         m_card   = 0;      ///< the cards played in the game before it (its place for gameAt())
    doko::Card  m_played;          ///< the card he played
    doko::Card  m_best;            ///< the card the strong bot prefers
    double      m_loss   = 0.0;    ///< what it cost on average: game points (about)
    double      m_augen  = 0.0;    ///< and Augen of his party
    std::string m_reason;          ///< the kind of mistake for the error profile ("review.fox" ...), empty for none
    ExplainT    m_why;             ///< why m_best was better, from what he could know ("tip.why.none": no principle)
    std::vector<doko::Card> m_before; ///< the cards already in the trick, empty when he led
    std::vector<doko::Card> m_alsoGood; ///< other cards nearly as good as m_best (less than SameValue behind it)
};

/** Cards less than this many game points behind the best count as nearly as good. The check with 300 deals
 *  scatters by about 0.06; the Herz-Dame behind the Pik-Dame in Rene's first game was 0.08 to 0.10 behind with
 *  3000 deals. */
constexpr double SameValue = 0.15;

/** @brief Whether a review's explanation names a principle (and not only that the card brings the most).
 *  @param[in] why the explanation of a costly card
 *  @return true when its key is one of the lessons' principles
 */
bool hasPrinciple( const ExplainT &why );

/** @brief The kind of mistake a principle stands for in the error profile: the reasons the profile has always had
 *         ("review.fox", "review.no_smear" ...) and newer ones ("review.high_trump", "review.take",
 *         "review.special", "review.ace", "review.lead", "review.discard"), each with a text and an advice.
 *  @param[in] key the explanation's key ("tip.why.s1.smear" ...)
 *  @return the profile's key, empty for a key that names no principle
 */
std::string profileCategory( const std::string &key );

/** The review of a game. */
struct GameReviewT
{
    std::vector<ReviewMoveT> m_moves;     ///< the costly cards, the most costly first
    int                      m_decisions = 0; ///< the cards he could choose (more than one allowed)
    double                   m_total     = 0.0; ///< the sum of the losses in game points
};

/** @brief Reviews a finished game from one seat.
 *  @param[in] game the finished game (its dealt hands, tricks and announcements)
 *  @param[in] seat the player
 *  @param[in] samples the worlds per decision (60 is a good balance)
 *  @param[in] seed the random numbers
 *  @return the review
 */
GameReviewT reviewGame( const doko::Game &game, int seat, int samples, std::uint64_t seed );

/** How a card of any player at the table compares with what he could have played. */
enum class PlayedE
{
    FORCED, ///< the only card allowed
    BEST,   ///< the card the strong bot prefers
    SAME,   ///< another card is ahead by a hair only (less than SameValue)
    WORSE   ///< another card would have brought clearly more
};

/** A card of any player, judged from what he could know at that moment. */
struct PlayedT
{
    PlayedE    m_kind = PlayedE::FORCED; ///< how it compares
    int        m_seat = 0;     ///< who played it
    doko::Card m_played;       ///< the card
    doko::Card m_best;         ///< the card the strong bot prefers (the same when it is the best)
    double     m_loss = 0.0;   ///< what it cost on average in game points (WORSE only)
    ExplainT   m_why;          ///< the principle behind the card, for WORSE the one behind the better card
};

/** @brief Judges a card anybody played, from his seat and with what he could know then („Warum hat Greta das
 *         gespielt?“).
 *  @param[in] game the finished game
 *  @param[in] card the cards played before it, 0 for the first of the game
 *  @param[in] samples the worlds (a card that seems to cost is checked again with more)
 *  @param[in] seed the random numbers
 *  @return the judgement
 */
PlayedT explainPlayed( const doko::Game &game, int card, int samples, std::uint64_t seed );

/** @brief A finished game as it stood at a moment: the deal, the announcements and the first cards played again.
 *  @param[in] game the finished game
 *  @param[in] cards the cards played up to the moment; the announcements made before the next card are included
 *  @return the game at that moment
 */
doko::Game gameAt( const doko::Game &game, int cards );

} // namespace trainer
