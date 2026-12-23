/** @file ShareCode.h
 *  @brief „Partie teilen“: a game as a code of twenty signs: the deal, the rules, the level, the characters, the
 *         dealer, and how it ended for the one who shares it.
 *
 *  The deal comes from its seed (doko::Rng gives the same numbers on every device), so the code carries the seed and
 *  not the cards. The signs are those of Crockford's base 32: no I, L, O or U, and what is typed as I, L or O is read
 *  as 1, 1 and 0. Thirteen of the hundred bits check the rest, so that a slip is noticed.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Round.h"

#include <optional>
#include <string>

namespace trainer
{

/** The signs of a code, by value. */
constexpr const char *ShareSigns = "0123456789ABCDEFGHJKMNPQRSTVWXYZ";

constexpr int ShareLength = 20; ///< the signs of a code, without the dashes
constexpr int ShareGroup  = 5;  ///< the signs between two dashes

/** A shared game: how to deal it again, and how it went. */
struct SharedGameT
{
    doko::RulesT       m_rules;                ///< the settings it was played with
    int                m_level  = 3;           ///< the opponents' level
    std::array<int, 3> m_cast   = { 0, 1, 2 }; ///< the characters in seats 1 to 3
    int                m_dealer = 3;           ///< who dealt
    std::uint64_t      m_seed   = 0;           ///< the deal's seed, at most 40 bits
    doko::OtherT       m_other;                ///< how it ended for the one who shares it
};

/** @brief A finished game as it is shared.
 *  @param[in] round the round with the finished game
 *  @return the shared game; nothing for a game that cannot be dealt again from a code (a Pflichtsolo, an old seed)
 */
std::optional<SharedGameT> sharedGame( const doko::Round &round );

/** @brief Writes the code.
 *  @param[in] game the shared game
 *  @return four groups of five signs with dashes between them
 */
std::string shareCode( const SharedGameT &game );

/** @brief The signs of a code in a text: typed or pasted, also from the middle of a message.
 *  @param[in] text the text
 *  @return the signs found, at most ShareLength, in capitals, without dashes; what cannot belong to a code is left out
 */
std::string shareSigns( const std::string &text );

/** @brief Reads a code.
 *  @param[in] text the code, or a message that contains it
 *  @return the game; nothing when no valid code is in it
 */
std::optional<SharedGameT> parseShareCode( const std::string &text );

/** @brief A round with the shared game dealt, before the reservation. It counts nowhere (doko::Round::m_practice).
 *  @param[in] game the shared game
 *  @return the round
 */
doko::Round sharedRound( const SharedGameT &game );

} // namespace trainer
