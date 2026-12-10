/** @file Analysis.h
 *  @brief The review of a game the player played himself: each of his cards judged by the strong bot from what he
 *         could know then, the costly ones marked and, where a simple rule explains it, given a reason.
 *  @author DokoCount
 */
#pragma once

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
    std::string m_reason;          ///< a text key for the reason ("review.fox" ...), empty when none fits
    std::vector<doko::Card> m_before; ///< the cards already in the trick, empty when he led
    std::vector<doko::Card> m_alsoGood; ///< other cards nearly as good as m_best (less than SameValue behind it)
};

/** Cards less than this many game points behind the best count as nearly as good. The check with 300 deals
 *  scatters by about 0.06; the Herz-Dame behind the Pik-Dame in Rene's first game was 0.08 to 0.10 behind with
 *  3000 deals. */
constexpr double SameValue = 0.15;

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

/** @brief A finished game as it stood at a moment: the deal, the announcements and the first cards played again.
 *  @param[in] game the finished game
 *  @param[in] cards the cards played up to the moment; the announcements made before the next card are included
 *  @return the game at that moment
 */
doko::Game gameAt( const doko::Game &game, int cards );

/** @brief A short reason why a card is good now, for the tip in the free game.
 *  @param[in] game the game; the player to play is the one advised
 *  @param[in] card the card advised
 *  @return a text key ("tip.smear" ...), empty when no simple rule fits
 */
std::string tipFor( const doko::Game &game, doko::Card card );

} // namespace trainer
