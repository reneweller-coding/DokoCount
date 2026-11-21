/** @file Task.h
 *  @brief One exercise of the trainer: what is shown, step by step, and what is asked.
 *
 *  A task is independent of the screen: the app shows the steps (a card, a trick, a trick taken by a side) in turn
 *  and asks the questions where they fall. The texts are keys; the German words are in assets/text.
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
    CARD_VALUE,     ///< one card: its points (stage 1)
    CARD_COMPARE,   ///< two cards: which counts more (stage 1)
    TRICK_ESTIMATE, ///< a trick: roughly how much, four ranges (stage 2)
    TRICK_SUM,      ///< two to four cards: exactly how much (stage 2)
    RUNNING_SUM,    ///< tricks that are all mine: the running total (stage 3)
    SIDE_SUM,       ///< tricks for two sides: the total of one side (stage 4)
    WATCH_GAME,     ///< a whole bot game: the points of one party (stage 5)
    TRUMP_HIGHER,   ///< two trumps: which is higher (K1)
    WHO_TAKES,      ///< a trick: which card takes it (K1)
    GROUP_COUNT,    ///< how many trumps or cards of a suit the deck has (K1)
    PLACEMENT       ///< the placement test: a mix (stage 0)
};

/** How a question is answered. */
enum class AnswerE : std::uint8_t
{
    NUMBER, ///< a number on the keypad
    CHOICE  ///< one of the choices; the answer is its index
};

/** One thing shown: a card, a pair, or a trick. */
struct StepT
{
    std::vector<doko::Card> m_cards;            ///< the cards, a trick in the order played
    int                     m_leader   = 0;     ///< the seat that led (tricks)
    int                     m_winner   = -1;    ///< the seat that took it (tricks), -1 for none
    bool                    m_counted  = false; ///< the trick goes to the side that is counted
    bool                    m_showSide = true;  ///< the side is marked on the table (an aid)
};

/** One question. */
struct QuestionT
{
    int                      m_afterStep = 0;               ///< asked when this step has been shown
    AnswerE                  m_kind      = AnswerE::NUMBER; ///< number or choice
    int                      m_answer    = 0;               ///< the right number, or the index of the right choice
    std::vector<std::string> m_choices;                     ///< the choices (text keys or card codes)
    std::string              m_prompt;                      ///< the question's text key
    int                      m_param     = 0;               ///< a value for the text (a suit, a party ...)
};

/** One exercise. */
struct TaskT
{
    TaskTypeE              m_type   = TaskTypeE::CARD_VALUE; ///< its kind
    std::string            m_lesson;                         ///< the lesson it belongs to ("A1" ...)
    std::uint64_t          m_seed   = 0;                     ///< made from this seed
    int                    m_rung   = 0;                     ///< the difficulty it was made at
    bool                   m_test   = false;                 ///< part of a stage test
    doko::RulesT           m_rules;                          ///< the deck
    std::vector<StepT>     m_steps;                          ///< what is shown
    std::vector<QuestionT> m_questions;                      ///< what is asked, in the order of m_afterStep
    bool                   m_showTable = false;              ///< the table of card values is visible (an aid)
    int                    m_tempoMs   = 0;                  ///< milliseconds per card when cards are played out
    int                    m_counted   = 0;                  ///< WATCH_GAME: the party counted (doko::PartyE as int)
    std::array<bool, 4>    m_countedSeats = {};              ///< the seats whose tricks are counted
};

} // namespace trainer
