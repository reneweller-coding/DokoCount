/** @file Bot.h
 *  @brief Computer players: what a player can know at the table, and simple rules for which card to play.
 *
 *  The bots only look at what a real player sees: their own hand, the cards on the table, the finished tricks and
 *  the announcements. They play plausibly rather than strongly: follow suit, give points to a partner who takes the
 *  trick (schmieren), take a trick with the cheapest card that does it (knapp überstechen), lead aces of the first
 *  run, and let Re lead trumps with a long trump hand. Their tricks should look like those at a real table; that is
 *  what the trainer needs from them (PLAN 7, phase 2). Stronger and more readable play is phase 9.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <array>
#include <optional>

namespace doko
{

/** What one player can know about the parties from what is public and from his own hand. */
class PartyView
{
public:
    /** @brief Reads the game from a player's seat.
     *  @param[in] game the game
     *  @param[in] seat the player who looks, 0 to 3
     */
    PartyView( const Game &game, int seat );

    /** @brief The party of a player, if the seat can know it.
     *  @param[in] player 0 to 3
     *  @return the party, or nothing while it is open
     */
    std::optional<PartyE> partyOf( int player ) const { return m_known[ player ]; }

    /** @brief Whether a player is known to play with the seat.
     *  @param[in] player 0 to 3 (the seat itself counts)
     *  @return true for a known partner
     */
    bool isPartner( int player ) const { return m_known[ player ].has_value() && *m_known[ player ] == m_own; }

    /** @brief Whether a player is known to play against the seat.
     *  @param[in] player 0 to 3
     *  @return true for a known opponent
     */
    bool isOpponent( int player ) const { return m_known[ player ].has_value() && *m_known[ player ] != m_own; }

private:
    PartyE                                      m_own;     ///< the seat's own party
    std::array<std::optional<PartyE>, PlayerCount> m_known; ///< what the seat knows of each player
};

/** The settings of a bot. */
struct BotStyleT
{
    double m_callChance  = 1.0;  ///< how often a bot with a strong hand announces (0: never)
    bool   m_conventions = true; ///< plays the DDV's usual conventions (Dame or Dulle vorspielen, Schmier-Regeln)
    bool   m_followUp    = false; ///< leads Kreuz or Pik again when its first run says so (followUpSign())
    bool   m_countRuns   = true; ///< leads the plain ace with the best runChance(), if at least m_aceChance
    double m_aceChance   = 0.0;  ///< the least runChance() for leading an ace (m_countRuns); measured: always lead it
    int    m_callEase    = 0;    ///< announces with this many trumps fewer than strongHand() asks (a character)
    bool   m_pullTrumps  = false; ///< draws trumps with a long trump hand also as Kontra (a character)
    int    m_leadRules   = 0;    ///< tried lead rules (tools/arena): 1 the plain suit with the best run chance instead
                                 ///< of the shortest; 2 a low trump when no plain suit has a fifth of a chance
};

/** @brief The chance that a plain suit led now goes round once without being trumped: every other player still
 *         holds a card of it. Counts the cards of the suit still out, the others' hand sizes and the voids they
 *         have shown (a shown void of a player not known as partner: no chance). Without nines Kreuz and Pik have
 *         six cards and Herz four, so this is often low.
 *  @param[in] game the game; the trick is empty
 *  @param[in] seat the player who would lead
 *  @param[in] suit the suit (not trump in this game)
 *  @return 0 to 1
 */
double runChance( const Game &game, int seat, SuitE suit );

/** @brief Which party should lead Kreuz or Pik again after its first run, by the DDV's conventions (V. 10/09/17,
 *         section 11). Kontra gives its tens at once, so tens still out are with Re, and the Kontra partner is
 *         probably void: Kontra leads again. With both tens in the trick it is the other way round: the Re partner is
 *         void. With nines the DDV's sums count (19 Augen and less, 29 and more); without nines every full run has 29
 *         or more, so the tens themselves are counted. Measured over 60000 bot games (23.12.2026): a player other
 *         than the winner is void for Kontra in 44 % after 19 and less (Re 30 %), for Re in 54 % after 29 and more
 *         (Kontra 24 %); without nines 85 against 53 % and 69 against 48 %.
 *  @param[in] trick the first run of the suit, complete
 *  @param[in] rules the deck
 *  @return the party, or nothing: no clear sign (trumped, another suit given, one ten only, or a second ace that was
 *          not played by the last player: after it the others hold their tens back)
 */
std::optional<PartyE> followUpSign( const TrickT &trick, const RulesT &rules );

/** @brief The card the DDV's conventions ask for now, for a figure that otherwise plays by itself (a strong level).
 *  @param[in] game the game; the figure is toPlay()
 *  @param[in] style which conventions it keeps (m_conventions, m_followUp)
 *  @return the card, or nothing when no convention applies
 */
std::optional<Card> conventionCard( const Game &game, const BotStyleT &style );

/** @brief The card a bot plays now.
 *  @param[in] game the game; the bot is the player to play
 *  @param[in] style the bot's settings
 *  @param[in,out] rng random numbers for choices between equal cards
 *  @return a legal card
 */
Card botCard( const Game &game, const BotStyleT &style, Rng &rng );

/** @brief Lets every bot that wants to and may announce do so (before the next card).
 *  @param[in,out] game the game
 *  @param[in] style the bots' settings
 *  @param[in,out] rng random numbers
 */
void botCalls( Game &game, const BotStyleT &style, Rng &rng );

/** @brief The strength of a hand for an announcement: long trumps and high trumps, against an average hand.
 *  @param[in] hand the cards
 *  @param[in] type the kind of game
 *  @param[in] rules the settings (the deck)
 *  @param[in] ease this many trumps fewer are enough
 *  @return true for a hand worth Re or Kontra
 */
bool strongHand( const std::vector<Card> &hand, GameTypeE type, const RulesT &rules, int ease );

/** @brief The cards a bot returns for the trumps of an Armut: plain cards that make it void in a suit, no aces, and
 *         low trumps only when the plain cards do not do.
 *  @param[in] cards its hand with the trumps handed over
 *  @param[in] count how many to return
 *  @return the cards
 */
std::vector<Card> povertyReturn( std::vector<Card> cards, int count );

/** @brief Deals and plays a whole game with four bots.
 *  @param[in] rules the settings
 *  @param[in] seed the deal and the choices come from it; the same seed gives the same game
 *  @param[in] style the bots' settings
 *  @return the finished game
 */
Game playBotGame( const RulesT &rules, std::uint64_t seed, const BotStyleT &style = BotStyleT() );

} // namespace doko
