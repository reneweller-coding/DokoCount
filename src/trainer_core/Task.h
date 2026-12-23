/** @file Task.h
 *  @brief One exercise of the trainer: what is shown, step by step, and what is asked.
 *
 *  A task is independent of the screen: the app shows the steps (a card, a trick, the own hand, a situation in
 *  words) in turn and asks the questions where they fall. Tasks in which the player plays a game himself
 *  (m_play) get their answers while the game runs: computeAnswer() reads them from the game at the moment of the
 *  question. The texts are keys; the German words are in assets/text.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Card.h"
#include "doko_core/Rules.h"

#include <array>
#include <cstdint>
#include <string>
#include <vector>

namespace trainer
{

/** The kinds of exercise. */
enum class TaskTypeE : std::uint8_t
{
    CARD_VALUE,     ///< one card: its points (A1)
    CARD_COMPARE,   ///< two cards: which counts more (A1)
    TRICK_ESTIMATE, ///< a trick: roughly how much, four ranges (A2)
    TRICK_SUM,      ///< two to four cards: exactly how much (A2)
    RUNNING_SUM,    ///< tricks that are all mine: the running total (A3)
    SIDE_SUM,       ///< tricks for two sides: the total of one side (A4)
    WATCH_GAME,     ///< a whole bot game: the points of one party (A5, A8 to A10)
    TRUMP_HIGHER,   ///< two trumps: which is higher (K1)
    WHO_TAKES,      ///< a trick: which card takes it (K1)
    GROUP_COUNT,    ///< how many trumps or cards of a suit the deck has (K1)
    PLACEMENT,      ///< the placement test: a mix (A0)
    DECISION,       ///< thresholds, absagen, endgame, solo (A6)
    PLAY,           ///< the player plays a game against three bots (A7, K8, P5, probe)
    CARD_TRACK,     ///< tricks watched, then: which cards are still out, how many, who is void (K2 to K7)
    PARTY_SIGNS,    ///< what the play tells about the parties (P1 to P3)
    PARTY_BETS,     ///< a game watched, bets on each player's party after every trick (P4)
    HAND_JUDGE,     ///< a hand to judge: read it, its tricks, its chances, announce or not (B1 to B8)
    SUIT_RUN,       ///< a plain-suit card led: how likely it goes through (K9)
    CARD_PLAY,      ///< Spielführung: which card to add, the endgame, solo or not (S1 to S3)
    BASICS          ///< Doppelkopf von null: the cards, trump and plain, following suit, the parties (E1 to E4)
};

/** What a step shows. */
enum class StepKindE : std::uint8_t
{
    CARDS,    ///< loose cards (a card, a pair, a part of a trick)
    TRICK,    ///< a trick as it was played at the table
    HAND,     ///< the own hand (seat 0)
    SITUATION ///< a situation in words (and maybe cards)
};

/** How a question is answered. */
enum class AnswerE : std::uint8_t
{
    NUMBER, ///< a number on the keypad
    CHOICE, ///< one of the choices; the answer is its index
    GRID    ///< several of the choices (cards or seats); the answer is a bit mask
};

/** How an answer is graded. */
enum class GradeE : std::uint8_t
{
    EXACT,     ///< only the right answer
    TOLERANCE, ///< a number within m_tolerance, or a choice within m_tolerance places
    BET,       ///< a bet of five steps (sure Kontra ... sure Re): right on the right side
    SET        ///< a choice; m_answer is a bit mask of the choices that count as right
};

/** The table around a card choice of the course Spielführung (S1, S2): what the player can see there. */
struct TableViewT
{
    bool                                   m_shown  = false; ///< there is a table to show
    std::array<std::vector<doko::Card>, 4> m_hands  = {};    ///< each seat's open hand (seat 0 unused; empty: hidden)
    std::array<int, 4>                     m_voids  = {};    ///< per seat the groups it is out of (bits 0 to 4)
    std::vector<doko::Card>                m_trick;          ///< the running trick so far
    int                                    m_leader = 0;     ///< the seat that led it
    std::vector<doko::Card>                m_pool;           ///< the cards the others still hold, whose is unknown
    std::array<int, 2>                     m_points = {};    ///< the Augen of Re and Kontra in the finished tricks
    std::array<int, 2>                     m_calls  = {};    ///< the announcements of Re and Kontra (doko::CallE)
    int                                    m_type   = 0;     ///< the kind of game (doko::GameTypeE)
    int                                    m_solo   = -1;    ///< the soloist, -1 in a normal game
    int                                    m_wedding = -1;   ///< the Hochzeiter while the wedding is open, else -1
    bool                                   m_noParties = false; ///< only the seats' names, no parties (E2)
};

/** One thing shown. */
struct StepT
{
    StepKindE                m_kind     = StepKindE::CARDS; ///< what it shows
    std::vector<doko::Card>  m_cards;                       ///< the cards, a trick in the order played
    int                      m_leader   = 0;                ///< the seat that led (tricks)
    int                      m_winner   = -1;               ///< the seat that took it (tricks), -1 for none
    bool                     m_counted  = false;            ///< the trick goes to the side that is counted
    bool                     m_showSide = true;             ///< the side is marked on the table (an aid)
    bool                     m_reveal   = false;            ///< the parties are shown from this step on
    std::string              m_text;                        ///< SITUATION: the text key
    std::vector<std::string> m_args;                        ///< SITUATION: values for the text
    TableViewT               m_view;                        ///< SITUATION (S1, S2): the table around the choice
};

/** One question. */
struct QuestionT
{
    int                      m_afterStep = 0;               ///< asked when this step has been shown
    AnswerE                  m_kind      = AnswerE::NUMBER; ///< number, choice or grid
    GradeE                   m_grade     = GradeE::EXACT;   ///< how it is graded
    int                      m_tolerance = 0;               ///< TOLERANCE: how far off still counts
    int                      m_answer    = 0;               ///< the right number, choice index or bit mask
    std::vector<std::string> m_choices;                     ///< the choices (text keys, card codes, "seat.N")
    std::string              m_prompt;                      ///< the question's text key
    int                      m_param     = 0;               ///< a value for the text (a suit, a party, a seat ...)
    std::vector<std::string> m_promptArgs;                  ///< values for the text ({0}, {1} ...); m_param if empty
    std::string              m_compute;                     ///< PLAY: what computeAnswer() reads from the game
    std::string              m_explain;                     ///< a text key that explains the answer
    std::vector<std::string> m_explainArgs;                 ///< values for that text
};

/** What somebody at the table says while the tricks run („Am lauten Tisch“, A11). */
struct TalkT
{
    int         m_step = 0;     ///< said when this step is shown
    int         m_seat = 1;     ///< the seat it comes from (1 to 3)
    int         m_who  = 0;     ///< the character (doko::character() index)
    std::string m_line;         ///< its line: "p1" (harmless), "n2" (with a number), "q1" (a question)
    bool        m_asks = false; ///< it waits for a reply (two choices, both fine) before the trick is turned
};

/** One exercise. */
struct TaskT
{
    TaskTypeE              m_type        = TaskTypeE::CARD_VALUE; ///< its kind
    std::string            m_lesson;                              ///< the lesson it belongs to ("A1" ...)
    std::uint64_t          m_seed        = 0;                     ///< made from this seed
    int                    m_rung        = 0;                     ///< the difficulty it was made at
    bool                   m_test        = false;                 ///< part of a stage test
    doko::RulesT           m_rules;                               ///< the deck
    std::vector<StepT>     m_steps;                               ///< what is shown
    std::vector<QuestionT> m_questions;                           ///< what is asked, in the order of m_afterStep
    bool                   m_showTable   = false;                 ///< the table of card values or trumps is visible
    int                    m_tempoMs     = 0;                     ///< ms per trick when tricks run by themselves (0: tap)
    int                    m_counted     = 0;                     ///< the party counted (doko::PartyE as int)
    std::array<bool, 4>    m_countedSeats = {};                   ///< the seats whose tricks are counted
    std::array<int, 4>     m_parties     = {};                    ///< each seat's party (doko::PartyE as int)
    bool                   m_partiesShown = true;                 ///< the parties are shown from the start
    std::vector<doko::Card> m_hand;                               ///< the own hand (seat 0), if shown
    int                    m_aids        = 0;                     ///< the level of the visible aids
    std::string            m_widget;                              ///< a memory technique's widget ("waage" ...)
    double                 m_passShare   = 1.0;                   ///< the share of questions that makes it right
    bool                   m_play        = false;                 ///< the player plays the game himself
    std::uint64_t          m_dealSeed    = 0;                     ///< PLAY: the deal
    std::vector<int>       m_histogram;                           ///< HAND_JUDGE: the outcomes of the rollouts
    std::string            m_reviewKey;                           ///< a repetition task: the item it repeats
    bool                   m_open        = false;                 ///< PLAY (E5): the other hands lie open
    bool                   m_guided      = false;                 ///< PLAY (E5): no announcements, each trick explained
    std::vector<TalkT>     m_talk;                                ///< A11: the talk at the table, at most one a step
};

/** @brief Whether an answer is right as the question grades it.
 *  @param[in] question the question
 *  @param[in] given the answer
 *  @return true when right
 */
bool isRight( const QuestionT &question, int given );

/** @brief The score of a bet against the truth, quadratic (1 best, 0 worst).
 *  @param[in] choice 0 (sure Kontra) to 4 (sure Re)
 *  @param[in] re the player is Re
 *  @return the score
 */
double betScore( int choice, bool re );

/** @brief The number of set bits of a grid answer.
 *  @param[in] mask the answer
 *  @return the count
 */
int bitCount( int mask );

} // namespace trainer
