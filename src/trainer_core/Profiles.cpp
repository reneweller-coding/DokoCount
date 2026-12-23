/** @file Profiles.cpp
 *  @brief The list of the profiles.
 *  @author DokoCount
 */
#include "trainer_core/Profiles.h"

#include "json.hpp"

#include <algorithm>

namespace trainer
{

namespace
{

/** @brief Whether a byte continues a character begun before (UTF-8).
 *  @param[in] c the byte
 *  @return true then
 */
bool continues( char c )
{
    return ( static_cast<unsigned char>( c ) & 0xC0 ) == 0x80;
}

} // namespace

int characterCount( const std::string &text )
{
    return static_cast<int>( std::count_if( text.begin(), text.end(), []( char c ) { return !continues( c ); } ) );
}

void dropCharacter( std::string &text )
{
    while ( !text.empty() && continues( text.back() ) )
        text.pop_back();
    if ( !text.empty() )
        text.pop_back();
}

std::string tidyName( const std::string &name )
{
    std::string out;
    for ( const char c : name )
    {
        if ( static_cast<unsigned char>( c ) < 32 || c == 127 || ( c == ' ' && ( out.empty() || out.back() == ' ' ) ) )
            continue;
        out += c;
    }
    while ( characterCount( out ) > ProfileNameMax )
        dropCharacter( out );
    while ( !out.empty() && out.back() == ' ' )
        out.pop_back();
    return out;
}

std::string fileName( const std::string &name )
{
    static const std::pair<const char *, const char *> written[] = {
        { "ä", "ae" }, { "ö", "oe" }, { "ü", "ue" }, { "Ä", "Ae" }, { "Ö", "Oe" }, { "Ü", "Ue" }, { "ß", "ss" } };
    std::string out;
    for ( size_t i = 0; i < name.size(); ++i )
    {
        const char c = name[ i ];
        if ( ( c >= 'a' && c <= 'z' ) || ( c >= 'A' && c <= 'Z' ) || ( c >= '0' && c <= '9' ) )
            out += c;
        else
            for ( const auto &[ letter, as ] : written )
                if ( name.compare( i, 2, letter ) == 0 )
                    out += as;
    }
    return out;
}

const ProfileT *findProfile( const ProfilesT &profiles, int id )
{
    for ( const ProfileT &p : profiles.m_list )
        if ( p.m_id == id )
            return &p;
    return nullptr;
}

int addProfile( ProfilesT &profiles, const std::string &name )
{
    const std::string tidy = tidyName( name );
    if ( tidy.empty() || static_cast<int>( profiles.m_list.size() ) >= ProfileMax )
        return -1;
    profiles.m_list.push_back( { profiles.m_next, tidy } );
    return profiles.m_next++;
}

bool renameProfile( ProfilesT &profiles, int id, const std::string &name )
{
    const std::string tidy = tidyName( name );
    for ( ProfileT &p : profiles.m_list )
        if ( p.m_id == id && !tidy.empty() )
        {
            p.m_name = tidy;
            return true;
        }
    return false;
}

bool removeProfile( ProfilesT &profiles, int id )
{
    if ( id == profiles.m_current || !findProfile( profiles, id ) )
        return false;
    std::erase_if( profiles.m_list, [ id ]( const ProfileT &p ) { return p.m_id == id; } );
    return true;
}

std::string saveProfiles( const ProfilesT &profiles )
{
    nlohmann::json list = nlohmann::json::array();
    for ( const ProfileT &p : profiles.m_list )
        list.push_back( { { "id", p.m_id }, { "name", p.m_name } } );
    return nlohmann::json( { { "version", 1 },
                             { "current", profiles.m_current },
                             { "next", profiles.m_next },
                             { "profiles", list } } )
        .dump( 2 );
}

bool loadProfiles( const std::string &text, ProfilesT &profiles )
{
    try
    {
        const nlohmann::json j = nlohmann::json::parse( text );
        ProfilesT            read;
        read.m_list.clear();
        for ( const nlohmann::json &p : j.at( "profiles" ) )
        {
            const int id = p.at( "id" ).get<int>();
            if ( id < 0 || findProfile( read, id ) || static_cast<int>( read.m_list.size() ) >= ProfileMax )
                continue;
            read.m_list.push_back( { id, tidyName( p.value( "name", std::string() ) ) } );
            read.m_next = std::max( read.m_next, id + 1 );
        }
        if ( read.m_list.empty() )
            return false;
        read.m_next    = std::max( read.m_next, j.value( "next", 1 ) );
        read.m_current = j.value( "current", 0 );
        if ( !findProfile( read, read.m_current ) )
            read.m_current = read.m_list.front().m_id;
        profiles = read;
        return true;
    }
    catch ( const std::exception & )
    {
        return false;
    }
}

} // namespace trainer
