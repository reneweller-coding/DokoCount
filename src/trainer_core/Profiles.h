/** @file Profiles.h
 *  @brief Several people on one device: the list of the profiles, each with its own progress file.
 *
 *  The list is a small file beside the progress of the first profile; the others keep their files in folders of their
 *  own ("profil-1" …). Without the list there is the one profile there always was.
 *
 *  @author DokoCount
 */
#pragma once

#include <string>
#include <vector>

namespace trainer
{

constexpr int ProfileMax     = 8;  ///< the most profiles
constexpr int ProfileNameMax = 14; ///< the longest name, in characters

/** One person's profile. */
struct ProfileT
{
    int         m_id = 0; ///< its number, never used again (0: the first, in the app's own folder)
    std::string m_name;   ///< its name (empty: the first one, not named yet)
};

/** The profiles. */
struct ProfilesT
{
    std::vector<ProfileT> m_list    = { ProfileT() }; ///< in the order they were made
    int                   m_current = 0;              ///< the id of the one who plays
    int                   m_next    = 1;              ///< the next id
};

/** @brief A name as it is kept: no blanks at the ends or doubled, no control characters, at most ProfileNameMax
 *         characters (not bytes: an umlaut counts once).
 *  @param[in] name what was typed
 *  @return the name, empty when nothing is left
 */
std::string tidyName( const std::string &name );

/** @brief The number of characters of a text in UTF-8.
 *  @param[in] text the text
 *  @return the count
 */
int characterCount( const std::string &text );

/** @brief Takes the last character of a text in UTF-8 off.
 *  @param[in,out] text the text
 */
void dropCharacter( std::string &text );

/** @brief A name as a part of a file name: letters and digits only, the umlauts written out.
 *  @param[in] name the name
 *  @return the part, empty when nothing is left
 */
std::string fileName( const std::string &name );

/** @brief A profile by its id.
 *  @param[in] profiles the profiles
 *  @param[in] id the id
 *  @return the profile, null when there is none
 */
const ProfileT *findProfile( const ProfilesT &profiles, int id );

/** @brief Adds a profile.
 *  @param[in,out] profiles the profiles
 *  @param[in] name its name
 *  @return its id, -1 when there is no name or no room
 */
int addProfile( ProfilesT &profiles, const std::string &name );

/** @brief Gives a profile another name.
 *  @param[in,out] profiles the profiles
 *  @param[in] id the profile
 *  @param[in] name the name
 *  @return false when there is no name or no such profile
 */
bool renameProfile( ProfilesT &profiles, int id, const std::string &name );

/** @brief Takes a profile off the list (its files are the caller's matter).
 *  @param[in,out] profiles the profiles
 *  @param[in] id the profile
 *  @return false for the one who plays and for one that is not there
 */
bool removeProfile( ProfilesT &profiles, int id );

/** @brief The list as text.
 *  @param[in] profiles the profiles
 *  @return JSON
 */
std::string saveProfiles( const ProfilesT &profiles );

/** @brief Reads the list.
 *  @param[in] text what saveProfiles() wrote
 *  @param[out] profiles the profiles, unchanged on failure
 *  @return false when the text is not such a list
 */
bool loadProfiles( const std::string &text, ProfilesT &profiles );

} // namespace trainer
