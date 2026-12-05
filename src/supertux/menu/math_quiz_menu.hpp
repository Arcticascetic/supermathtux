//  SuperTux - SuperMathTux feature
//  Modal multiple-choice math quiz menu shown during gameplay.
#pragma once

#include <functional>
#include <vector>

#include "gui/menu.hpp"
#include "supertux/math_question.hpp"

class MathQuizMenu final : public Menu
{
public:
  /** Answers submitted within this window earn a Quick Thinker coin bonus. */
  static constexpr float QUICK_ANSWER_SEC = 8.0f;

  /** on_answered(correct, elapsed_sec) is always called exactly once when the
      feedback banner finishes and the menu closes. */
  MathQuizMenu(const MathQuestion& question,
               int current_streak,
               std::function<void(bool, float)> on_answered);
  ~MathQuizMenu() override = default;

  void menu_action(MenuItem& item) override;
  bool on_back_action() override { return false; } // Force an answer; no ESC skip.
  void process_action(const MenuAction& action) override;
  void event(const SDL_Event& ev) override;

private:
  MathQuestion m_question;
  std::function<void(bool, float)> m_on_answered;
  bool m_answered = false;
  bool m_finished = false;
  bool m_was_correct = false;
  float m_open_time = 0.0f;
  float m_answer_time = 0.0f;
  float m_answer_elapsed = 0.0f;
  float m_close_time = 0.0f;
  std::vector<int> m_answer_item_indices;
  int m_status_item_index = -1;

  void answer(int index);
  void finish();
};
