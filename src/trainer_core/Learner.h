/** @file Learner.h
 *  @brief Simulated learners: they answer tasks with a chance of being right that grows with practice, and make
 *         the kinds of mistake the trainer must recognise.
 *
 *  Used by the tests and tools/sim_learners to check that the difficulty stays in its band, that nobody gets stuck
 *  and that the mistakes are sorted right (PLAN 7, trainer_core); later by the app's --autoplay.
 *
 *  @author DokoCount
 */
#pragma once

#include "doko_core/Rng.h"
#include "trainer_core/Errors.h"
#include "trainer_core/Task.h"

#include <array>
#include <vector>

namespace trainer
{

/** What a simulated learner can do at the start and how fast it learns. Skills are chances, 0 to 1. */
struct LearnerProfileT
{
    double m_value   = 0.85; ///< knows a card's value
    double m_pattern = 0.80; ///< adds up a trick right
    double m_memory  = 0.85; ///< keeps a running total over one more trick
    double m_side    = 0.85; ///< gives an unmarked trick to the right side
    double m_deck    = 0.80; ///< knows the trump order and who takes a trick
    double m_learn   = 0.03; ///< each answer closes this share of the gap to 1
    double m_speed   = 1.0;  ///< time factor (2: twice as slow)
    std::array<double, 5> m_mix = { 0.3, 0.15, 0.15, 0.15, 0.25 }; ///< mistakes: missed trick, wrong side, ace as ten, carry, trick value
};

/** A simulated learner. */
class SimLearner
{
public:
    /** @brief Makes a learner.
     *  @param[in] profile its skills
     *  @param[in] seed its random numbers
     */
    SimLearner( const LearnerProfileT &profile, std::uint64_t seed )
        : m_profile( profile ), m_rng( seed )
    {
    }

    /** @brief Answers all questions of a task and learns from it.
     *  @param[in] task the task
     *  @param[out] seconds the time it took
     *  @param[out] made the kind of mistake made per question (NONE when right)
     *  @return the answers
     */
    std::vector<int> answer( const TaskT &task, double &seconds, std::vector<ErrorE> &made );

    /** @brief The skills as they are now.
     *  @return them
     */
    const LearnerProfileT &profile() const { return m_profile; }

private:
    /** @brief Moves a skill towards 1.
     *  @param[in,out] skill the skill
     */
    void learn( double &skill ) const { skill += m_profile.m_learn * ( 1.0 - skill ); }

    LearnerProfileT m_profile; ///< the skills, growing
    doko::Rng       m_rng;     ///< random numbers
};

/** @brief A random learner: some quick, some slow, some forgetful.
 *  @param[in,out] rng random numbers
 *  @return the profile
 */
LearnerProfileT randomProfile( doko::Rng &rng );

} // namespace trainer
