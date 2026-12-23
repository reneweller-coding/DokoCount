/** @file Round.h
 *  @brief A round of free games at one table: the deal and the dealer, the reservations, the opponents' strength,
 *         the moves of the game (to take a card back and to continue later), and the tournament list of 24 games
 *         with a Pflichtsolo for each player (TSR 4.1, 4.2, 4.3, 8.5, 8.6).
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Game.h"

#include <array>
#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace doko
{

/** The levels of the opponents: 0 Anfänger to 4 Profi. */
constexpr int LevelCount = 5;

/** The games of a tournament round (TSR 8.5.1). */
constexpr int TournamentGames = 24;

/** @brief The samples the strong bot draws at a level.
 *  @param[in] level 0 to LevelCount - 1
 *  @return 0 for the simple bots (levels 0 and 1)
 */
int levelSamples( int level );

/** @brief The rating a level stands for (start values; the player's rating is measured against them).
 *  @param[in] level 0 to LevelCount - 1
 *  @return the rating
 */
int levelRating( int level );

/** @brief The player's rating after a game against three bots of a level (Elo, K = 20).
 *  @param[in] rating the rating before
 *  @param[in] level the opponents' level
 *  @param[in] result 1 won, 0 lost, 0.5 nobody won
 *  @return the rating after
 */
double updateRating( double rating, int level, double result );

/** One invented opponent: a name and a way of playing; the level sets how well it plays. */
struct CharacterT
{
    const char *m_id;         ///< the text keys "char." plus the id (name) and the same plus ".about" (the way of playing)
    double      m_callBias;   ///< strong levels: added to the margin an announcement must bring (game points)
    double      m_callChance; ///< simple levels: how often a strong hand is announced
    int         m_callEase;   ///< simple levels: this many trumps fewer are enough to announce
    bool        m_pullTrumps; ///< draws trumps with a long trump hand, also as Kontra
    double      m_soloBias;   ///< added to the margin a Lustsolo must bring (game points)
};

/** The characters to choose from. */
constexpr int CharacterCount = 8;

/** @brief A character.
 *  @param[in] index 0 to CharacterCount - 1 (others are clamped)
 *  @return the character
 */
const CharacterT &character( int index );

/** Whether the figures give the signs of the DDV's conventions (leading a Dame or a Dulle, Schmier-Regeln). */
enum class SignsE : std::uint8_t
{
    NONE,  ///< never
    LEVEL, ///< as the level does: the simple bot gives them, the strong ones play what their samples say
    ALWAYS ///< every figure but the beginner
};
constexpr int SignsCount = 3; ///< how many of them there are

/** How the figures keep to the conventions: a way of playing, not a rule of the game. */
struct HabitsT
{
    SignsE m_signs    = SignsE::LEVEL; ///< the signs
    bool   m_followUp = false;         ///< Kreuz and Pik led again after their first run (followUpSign())
};

/** @brief The card a bot of a level plays now.
 *  @param[in] game the game; the bot is the player to play
 *  @param[in] level the level
 *  @param[in] seed the random choices come from it
 *  @param[in] samples at most this many samples (the device's time budget); 0 for the level's own number
 *  @param[in] who the bot's character, -1 for none
 *  @param[in] habits how it keeps to the conventions
 *  @return a legal card
 */
Card levelCard( const Game &game, int level, std::uint64_t seed, int samples = 0, int who = -1,
                const HabitsT &habits = HabitsT() );

/** @brief The beginner's card (level 0): the simple bot without conventions, and one card in four a slip.
 *  @param[in] game the game; the player is toPlay()
 *  @param[in,out] rng random numbers
 *  @param[in] typical the slip is one beginners make (top trump where a small one does, a full card given away,
 *             a bare ten led); otherwise any allowed card (the older behaviour, kept for tools/arena)
 *  @return the card
 */
Card beginnerCard( const Game &game, Rng &rng, bool typical );

/** @brief Lets the bot to play announce, as a bot of a level would.
 *  @param[in,out] game the game
 *  @param[in] level the level
 *  @param[in] seed the random choices come from it
 *  @param[in] who the bot's character, -1 for none
 */
void levelCalls( Game &game, int level, std::uint64_t seed, int who = -1 );

/** What a player says in the reservation (TSR 4.1). */
enum class ReserveE : std::uint8_t
{
    HEALTHY, ///< gesund (with both Kreuz-Damen: the wedding is announced)
    SILENT,  ///< stille Hochzeit
    SOLO,    ///< a solo
    POVERTY  ///< house rule Armut: hand the few trumps over
};

/** Where the game stands before its first card. */
enum class StageE : std::uint8_t
{
    RESERVE,   ///< the reservations are open
    ASKED,     ///< Armut: the player is asked whether to take the trumps
    RETURNING, ///< Armut: the player has taken them and chooses the cards to return
    PLAYING,   ///< the game runs or is over
    NOBODY     ///< Armut: nobody took the trumps, the same dealer deals again
};

/** How the game came about: the setup it can be dealt again from. */
struct SetupT
{
    ReserveE  m_kind    = ReserveE::HEALTHY;  ///< the winning reservation
    GameTypeE m_type    = GameTypeE::NORMAL;  ///< the solo's kind
    int       m_soloist = -1;                 ///< who plays the solo or has the Armut
    int       m_leader  = 0;                  ///< who leads to the first trick
    bool      m_duty    = false;              ///< the solo is a Pflichtsolo
    bool      m_shown   = false;              ///< the Pflichtsolo was forced at the end of the round ("vorgeführt")
    PovertyT  m_poverty;                      ///< the exchange of an Armut
};

/** One move: an announcement or a card. */
struct MoveT
{
    bool  m_call   = false;          ///< an announcement, else a card
    int   m_player = 0;              ///< who
    CallE m_level  = CallE::NONE;    ///< the level announced
    Card  m_card   = {};             ///< the card played
};

/** How a shared game ended for the one who shared it („Partie teilen“). */
struct OtherT
{
    bool   m_set    = false;      ///< there is something to compare with
    PartyE m_party  = PartyE::RE; ///< the party he played
    int    m_augen  = 0;          ///< its Augen
    int    m_points = 0;          ///< his game points
};

/** A round of free games: player 0 against three bots. */
class Round
{
public:
    /** @brief Deals the next game: the dealer moves on, except after a Pflichtsolo that was not forced (TSR 4.2.5).
     *  @param[in] rules the settings for this game
     *  @param[in] seed the deal comes from it
     */
    void deal( const RulesT &rules, std::uint64_t seed );

    /** @brief The player left of the dealer, who leads unless a Pflichtsolo is played.
     *  @return 0 to 3
     */
    int leftOfDealer() const { return ( m_dealer + 1 ) % PlayerCount; }

    /** @brief Whether each player owes a Pflichtsolo: in a tournament round, or by the house rule in a free list.
     *  @return true then
     */
    bool dutyOn() const { return m_tournament || ( m_rules.m_duty && !m_practice ); }

    /** @brief Whether a player still owes the Pflichtsolo of the round.
     *  @param[in] seat 0 to 3
     *  @return true before the player's Pflichtsolo where dutyOn()
     */
    bool owesSolo( int seat ) const { return dutyOn() && !m_soloDone[ seat ]; }

    /** @brief Whether a player may declare an Armut: the house rule is on and he has at most PovertyTrumps trumps.
     *  @param[in] seat 0 to 3
     *  @return true then
     */
    bool mayPoverty( int seat ) const;

    /** @brief The player who must play the Pflichtsolo now (TSR 4.2.3: as many open Pflichtsoli as games left).
     *  @return 0 to 3, or -1
     */
    int presented() const;

    /** @brief Whether the tournament round is over.
     *  @return true after 24 games
     */
    bool roundOver() const { return m_tournament && m_games >= TournamentGames; }

    /** @brief Starts the game from the player's reservation and the bots' (TSR 4.1.5 to 4.1.7: Pflichtsolo before
     *         Lustsolo before a wedding, the front seat first; an Armut by the house rule comes after the solos and
     *         before a wedding). With an Armut the game may have to wait for the player, see m_stage.
     *  @param[in] reserve what the player says
     *  @param[in] type the player's solo
     *  @param[in] seed the bots' choices come from it
     */
    void begin( ReserveE reserve, GameTypeE type, std::uint64_t seed );

    /** @brief The player's answer to an Armut (stage ASKED). After a no the next players are asked.
     *  @param[in] take take the trumps
     */
    void answerPoverty( bool take );

    /** @brief The cards the player returns for the trumps taken (stage RETURNING); the game begins then.
     *  @param[in] cards as many as were handed over, from takenHand()
     *  @return false when they are not (nothing changes then)
     */
    bool returnCards( const std::vector<Card> &cards );

    /** @brief The player's hand together with the trumps of an Armut taken.
     *  @return the cards
     */
    std::vector<Card> takenHand() const;

    /** @brief The hands as they are played: the deal, after the exchange of an Armut.
     *  @return the four hands
     */
    std::array<std::vector<Card>, PlayerCount> playedHands() const;

    /** @brief Plays a card for the player to play and records it.
     *  @param[in] card the card
     *  @return false when it is not allowed
     */
    bool play( Card card );

    /** @brief Announces and records it.
     *  @param[in] player 0 to 3
     *  @param[in] level the level
     *  @return false when it is not allowed
     */
    bool call( int player, CallE level );

    /** @brief One step of the bot to play: its announcements, then its card.
     *  @param[in] seed the bot's choices come from it
     *  @param[in] samples at most this many samples for the strong bot (0: the level's own)
     *  @param[in] habits how the figures keep to the conventions
     */
    void botStep( std::uint64_t seed, int samples = 0, const HabitsT &habits = HabitsT() );

    /** @brief Writes the finished game onto the list: sums, games, Pflichtsoli, the next dealer. */
    void finish();

    /** @brief Takes back the player's last card and everything after it.
     *  @return false when there is nothing to take back
     */
    bool undo();

    /** @brief Turns the round into a practice position: the same deal and the same moves up to a card, from where
     *         the player plays on. The game is not written onto the list (finish() only marks it done).
     *  @param[in] cards the cards played before the position (the next card is the one to play again)
     *  @return false when there is no game or it has no card at that place (the round is unchanged then)
     */
    bool practiceFrom( int cards );

    /** @brief Seats three different characters at the table, at random.
     *  @param[in] seed the choice comes from it
     */
    void castFrom( std::uint64_t seed );

    /** @brief The character in a seat.
     *  @param[in] seat 1 to 3 (the bots)
     *  @return the index into character(), -1 for seat 0
     */
    int characterAt( int seat ) const { return seat > 0 && seat < PlayerCount ? m_cast[ seat - 1 ] : -1; }

    /** @brief The round as text, to continue it later.
     *  @return the text
     */
    std::string save() const;

    /** @brief Reads a round written by save().
     *  @param[in] text the text
     *  @return false when it cannot be read (the round is unchanged then)
     */
    bool load( const std::string &text );

    RulesT                                     m_rules;              ///< the settings of the game dealt
    int                                        m_level      = 3;     ///< the opponents' level
    bool                                       m_tournament = false; ///< a tournament round of 24 games
    int                                        m_dealer     = 3;     ///< who dealt the game
    int                                        m_games      = 0;     ///< the games written down
    std::array<int, PlayerCount>               m_totals     = {};    ///< the list's sums
    std::array<bool, PlayerCount>              m_soloDone   = {};    ///< the Pflichtsolo is played
    int                                        m_dutyGames  = 0;     ///< free list with Pflichtsoli: games of these 24
    bool                                       m_dealAgain  = false; ///< the dealer deals again (after a Pflichtsolo)
    std::uint64_t                              m_seed       = 0;     ///< the deal's seed
    std::array<std::vector<Card>, PlayerCount> m_hands;              ///< the deal
    SetupT                                     m_setup;              ///< how the game came about
    StageE                                     m_stage = StageE::RESERVE; ///< where it stands before the first card
    std::vector<MoveT>                         m_moves;              ///< the moves so far
    std::optional<Game>                        m_game;               ///< the game, once begun
    bool                                       m_written    = false; ///< the finished game is on the list
    int                                        m_undos      = 0;     ///< cards taken back in this game
    int                                        m_tips       = 0;     ///< tips asked for in this game
    bool                                       m_practice   = false; ///< a practice position: counts nowhere
    OtherT                                     m_other;              ///< a shared game: how it ended for the other
    std::array<int, PlayerCount - 1>           m_cast       = { 0, 1, 2 }; ///< the characters in seats 1 to 3

private:
    /** @brief Asks the players after the one with the Armut in turn, until one takes the trumps, the player must
     *         answer, or nobody is left.
     *  @param[in] from the first to ask, 1 for the left neighbour of the Armut
     */
    void askPoverty( int from );

    /** @brief The exchange of an Armut is done: the game begins.
     *  @param[in] taker who took the trumps
     *  @param[in] back the cards returned
     */
    void exchange( int taker, const std::vector<Card> &back );

    /** @brief The game from the setup and the first moves.
     *  @param[in] count how many moves
     *  @return the game
     */
    Game rebuild( size_t count ) const;

    std::uint64_t m_askSeed = 0; ///< the bots' choices about an Armut come from it
};

/** @brief Whether a solo should be declared, and which (the strong bot's rollouts).
 *  @param[in] rules the settings
 *  @param[in] hand the hand
 *  @param[in] seat the player
 *  @param[in] leader who leads to the first trick
 *  @param[in] seed the deals come from it
 *  @param[in] forced a solo must be played: the best one even if it loses
 *  @param[out] type the solo
 *  @param[in] margin what a Lustsolo must bring on average (game points)
 *  @return true when a solo is declared
 */
bool chooseSolo( const RulesT &rules, const std::vector<Card> &hand, int seat, int leader, std::uint64_t seed,
                 bool forced, GameTypeE &type, double margin = 0.5 );

} // namespace doko
