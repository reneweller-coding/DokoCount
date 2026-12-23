/** @file Glossary.cpp
 *  @brief The cards of „Begriffe und Regeln“ and the search for their words in a text.
 *  @author DokoCount
 */
#include "trainer_core/Glossary.h"

#include <algorithm>

namespace trainer
{

namespace
{

/** @brief Whether the character that starts at a byte belongs to a word: a Latin letter, a digit, or a letter of
 *         two bytes (ä, ö, ü, ß, U+0080 to U+07FF); the typographic marks of three bytes („ “ – …) do not.
 *  @param[in] text the text (UTF-8)
 *  @param[in] at where the character starts
 *  @return true for a part of a word
 */
bool wordAt( const std::string &text, size_t at )
{
    const unsigned char u = static_cast<unsigned char>( text[ at ] );
    const bool ascii = ( u >= 'a' && u <= 'z' ) || ( u >= 'A' && u <= 'Z' ) || ( u >= '0' && u <= '9' );
    return ascii || ( u >= 0xC0 && u < 0xE0 );
}

/** @brief Where the character before a byte starts (over the continuation bytes of UTF-8).
 *  @param[in] text the text
 *  @param[in] at a byte after the start of the text
 *  @return the first byte of the character before it
 */
size_t before( const std::string &text, size_t at )
{
    size_t from = at - 1;
    while ( from > 0 && ( static_cast<unsigned char>( text[ from ] ) & 0xC0 ) == 0x80 )
        --from;
    return from;
}

} // namespace

const std::vector<GlossaryEntryT> &glossary()
{
    using G = GlossaryGroupE;
    using H = HouseRuleE;
    static const std::vector<GlossaryEntryT> all = {
        { "trumpf", G::CARDS, H::SWINES },  { "fehl", G::CARDS, H::NINES },       { "dulle", G::CARDS, H::TEN },
        { "augen", G::CARDS, H::NINES },    { "volle", G::CARDS, H::NONE },       { "lusche", G::CARDS, H::NONE },
        { "schweine", G::CARDS, H::SWINES }, { "hyperschweine", G::CARDS, H::HYPER },
        { "bedienen", G::PLAY, H::NONE },    { "stich", G::PLAY, H::TEN },
        { "schmieren", G::PLAY, H::NONE },  { "rekontra", G::PARTIES, H::NONE },  { "ansage", G::PARTIES, H::NINES },
        { "vorbehalt", G::GAMES, H::NONE }, { "hochzeit", G::GAMES, H::NONE },    { "solo", G::GAMES, H::NONE },
        { "pflichtsolo", G::GAMES, H::DUTY }, { "armut", G::GAMES, H::POVERTY }, { "spielwert", G::SCORE, H::NONE }, { "doppelkopf", G::SCORE, H::NONE },
        { "fuchs", G::SCORE, H::SWINES },   { "karlchen", G::SCORE, H::CAUGHT },
    };
    return all;
}

const GlossaryEntryT *findGlossary( const std::string &id )
{
    for ( const GlossaryEntryT &e : glossary() )
        if ( e.m_id == id )
            return &e;
    return nullptr;
}

std::vector<std::string> splitWords( const std::string &list )
{
    std::vector<std::string> out;
    size_t                   at = 0;
    while ( at <= list.size() )
    {
        const size_t end  = std::min( list.find( ',', at ), list.size() );
        size_t       from = at, to = end;
        while ( from < to && list[ from ] == ' ' )
            ++from;
        while ( to > from && list[ to - 1 ] == ' ' )
            --to;
        if ( to > from )
            out.push_back( list.substr( from, to - from ) );
        at = end + 1;
    }
    return out;
}

std::vector<std::string> findTerms( const std::string &text, const TermWordsT &words, int most )
{
    // Each card at its first whole word in the text.
    std::vector<std::pair<size_t, std::string>> found;
    for ( const auto &[ id, forms ] : words )
    {
        size_t first = std::string::npos;
        for ( const std::string &w : forms )
            for ( size_t at = text.find( w ); at != std::string::npos && at < first; at = text.find( w, at + 1 ) )
            {
                const bool open  = at == 0 || !wordAt( text, before( text, at ) );
                const bool close = at + w.size() >= text.size() || !wordAt( text, at + w.size() );
                if ( open && close )
                {
                    first = at;
                    break;
                }
            }
        if ( first != std::string::npos )
            found.push_back( { first, id } );
    }
    std::stable_sort( found.begin(), found.end(), []( const auto &a, const auto &b ) { return a.first < b.first; } );
    std::vector<std::string> out;
    for ( const auto &f : found )
        if ( static_cast<int>( out.size() ) < most )
            out.push_back( f.second );
    return out;
}

} // namespace trainer
