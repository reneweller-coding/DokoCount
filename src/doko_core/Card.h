/** @file Card.h
 *  @brief The cards of the Doppelkopf deck: suits, ranks, points (TSR 2.2).
 *
 *  The deck has every card twice (TSR 2.2.1). With nines it has 48 cards, without (the default of this program)
 *  40; the nines are worth nothing, so both decks hold 240 points (TSR 2.2.2).
 *
 *  @author DokoCount
 */
#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <string_view>
#include <vector>

namespace doko
{

/** The four suits (TSR 2.2.1): Kreuz, Pik, Herz, Karo. */
enum class SuitE : std::uint8_t
{
    CLUBS,   ///< Kreuz
    SPADES,  ///< Pik
    HEARTS,  ///< Herz
    DIAMONDS ///< Karo
};

/** The six ranks, lowest first. */
enum class RankE : std::uint8_t
{
    NINE,  ///< Neun, 0 points
    JACK,  ///< Bube, 2 points
    QUEEN, ///< Dame, 3 points
    KING,  ///< König, 4 points
    TEN,   ///< Zehn, 10 points
    ACE    ///< Ass, 11 points
};

constexpr int SuitCount  = 4;   ///< suits in the deck
constexpr int RankCount  = 6;   ///< ranks in a suit
constexpr int KindCount  = 24;  ///< different cards (each is in the deck twice)
constexpr int DeckPoints = 240; ///< the points of the whole deck, with or without nines

/** One card: a suit and a rank. The two copies of a card are equal. */
struct Card
{
    SuitE m_suit = SuitE::CLUBS; ///< its suit
    RankE m_rank = RankE::NINE;  ///< its rank

    /** @brief Two cards are equal when suit and rank are.
     *  @param[in] other the card to compare with
     *  @return true when both are the same card
     */
    constexpr bool operator==( const Card &other ) const
    {
        return m_suit == other.m_suit && m_rank == other.m_rank;
    }
};

/** @brief The points of a card (TSR 2.2.2).
 *  @param[in] card the card
 *  @return 11, 10, 4, 3, 2 or 0
 */
int points( Card card );

/** @brief The points of several cards.
 *  @param[in] cards the cards
 *  @return their sum
 */
int points( const std::vector<Card> &cards );

/** @brief A number for each different card, 0 to 23 (suit times 6 plus rank).
 *  @param[in] card the card
 *  @return its index
 */
int kindOf( Card card );

/** @brief The card with an index from kindOf().
 *  @param[in] kind 0 to 23
 *  @return the card
 */
Card cardOfKind( int kind );

/** @brief A short code for logs and tests: suit C, S, H, D and rank 9, J, Q, K, T, A ("CQ" is the Kreuz-Dame).
 *  @param[in] card the card
 *  @return two characters
 */
std::string code( Card card );

/** @brief Reads a code written by code().
 *  @param[in] text two characters
 *  @return the card, or nothing when the text is no card
 */
std::optional<Card> parseCard( std::string_view text );

/** @brief Reads several codes separated by spaces ("CQ HT DA").
 *  @param[in] text the codes
 *  @return the cards; codes that are no card are left out
 */
std::vector<Card> parseCards( std::string_view text );

/** @brief The deck: every card twice, the nines only when asked for.
 *  @param[in] nines true for 48 cards, false for 40
 *  @return the cards in a fixed order
 */
std::vector<Card> makeDeck( bool nines );

} // namespace doko
