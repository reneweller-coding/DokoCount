/** @file Glossary.h
 *  @brief „Begriffe und Regeln“ (docs/PLAN_1.4.md section 7, I3): the words of Doppelkopf as cards to look up, in
 *         groups, and the search for them in a text, so that an explanation can offer the cards of the words it uses.
 *
 *  The entries' texts are in assets/text (keys gl.ID.name, .text, .tsr, .house, .words); here are their order,
 *  their group and which house rule a card speaks of. Pure functions, without raylib.
 *
 *  @author DokoCount
 */
#pragma once

#include <string>
#include <utility>
#include <vector>

namespace trainer
{

/** The groups of the glossary, in the order of the page. */
enum class GlossaryGroupE
{
    CARDS,   ///< Karten: Trumpf, Fehl, Dulle, Augen ...
    PLAY,    ///< Spielen: Bedienen, Stich, Schmieren
    PARTIES, ///< Parteien und Ansagen
    GAMES,   ///< Spielarten: Vorbehalt, Hochzeit, Solo, Pflichtsolo
    SCORE,   ///< Wertung: Spielwert, Doppelkopf, Fuchs, Karlchen
    COUNT    ///< the number of groups
};

/** The house rule a card speaks of besides the TSR (its state is shown from the settings). */
enum class HouseRuleE
{
    NONE,   ///< none
    TEN,    ///< the second Herz-Zehn beats the first
    SWINES, ///< Schweine
    NINES,  ///< the deck without nines
    CAUGHT, ///< Karlchen fangen
    HYPER,  ///< Hyperschweine
    DUTY,   ///< Pflichtsoli in a free list
    POVERTY ///< Armut
};

/** One card of the glossary. */
struct GlossaryEntryT
{
    std::string    m_id;                       ///< its key in the texts ("dulle": gl.dulle.name ...)
    GlossaryGroupE m_group = GlossaryGroupE::CARDS; ///< its group
    HouseRuleE     m_house = HouseRuleE::NONE; ///< the house rule its note is about
};

/** @brief All cards of the glossary, group by group.
 *  @return them
 */
const std::vector<GlossaryEntryT> &glossary();

/** @brief A card of the glossary by its id.
 *  @param[in] id "dulle" ...
 *  @return the card, or nullptr
 */
const GlossaryEntryT *findGlossary( const std::string &id );

/** The words a card is found by: its id and the forms of its word ("Dulle", "Dullen"). */
using TermWordsT = std::vector<std::pair<std::string, std::vector<std::string>>>;

/** @brief Splits a list of words written with commas ("Dulle, Dullen").
 *  @param[in] list the list
 *  @return the words, without the spaces around them; empty ones are left out
 */
std::vector<std::string> splitWords( const std::string &list );

/** @brief The cards whose words a text uses, in the order they first come, each once: a word counts only whole (not
 *         inside a longer word; a hyphen ends a word, so „Re“ is found in „Re-Partei“).
 *  @param[in] text the text (UTF-8)
 *  @param[in] words the cards' ids and their words
 *  @param[in] most the most cards to give
 *  @return the cards' ids
 */
std::vector<std::string> findTerms( const std::string &text, const TermWordsT &words, int most );

} // namespace trainer
