//  SuperTux - SuperMathTux feature
#include "supertux/menu/math_quiz_menu.hpp"

#include <algorithm>
#include <string>
#include <vector>

#include "audio/sound_manager.hpp"
#include "gui/menu_item.hpp"
#include "gui/menu_manager.hpp"
#include "supertux/globals.hpp"
#include "supertux/resources.hpp"
#include "util/gettext.hpp"
#include "video/video_system.hpp"
#include "video/viewport.hpp"

namespace {

// Ignore accidental Jump/Action/click right as the quiz pops up mid-jump.
constexpr float INPUT_LOCK_SEC = 0.4f;
// Brief feedback banner durations (longer on wrong answers so kids can read
// the right answer; can also be dismissed early after DISMISS_GRACE_SEC).
constexpr float CORRECT_FEEDBACK_SEC = 0.75f;
constexpr float WRONG_FEEDBACK_SEC = 1.35f;
constexpr float DISMISS_GRACE_SEC = 0.35f;

std::vector<std::string> wrap_question_lines(const std::string& text, float max_width)
{
  std::vector<std::string> lines;
  if (!Resources::normal_font || text.empty())
  {
    lines.push_back(text);
    return lines;
  }
  std::string remaining = text;
  while (!remaining.empty())
  {
    std::string overflow;
    std::string line = Resources::normal_font->wrap_to_width(remaining, max_width, &overflow);
    if (line.empty())
    {
      lines.push_back(remaining);
      break;
    }
    lines.push_back(line);
    remaining = overflow;
  }
  return lines;
}

} // namespace

MathQuizMenu::MathQuizMenu(const MathQuestion& question,
                           int current_streak,
                           std::function<void(bool, float)> on_answered) :
  m_question(question),
  m_on_answered(std::move(on_answered)),
  m_open_time(g_real_time)
{
  std::string title = _("Math Challenge!");
  if (current_streak > 0)
    title += "  (Streak: " + std::to_string(current_streak) + ")";
  add_label(title);
  add_hl();

  const float max_width = std::clamp(static_cast<float>(SCREEN_WIDTH) - 120.0f, 360.0f, 720.0f);
  for (const auto& line : wrap_question_lines(m_question.question_text, max_width))
    add_inactive(line, true);

  add_hl();
  m_answer_item_indices.reserve(m_question.answers.size());
  for (size_t i = 0; i < m_question.answers.size(); ++i)
  {
    const int idx = static_cast<int>(i);
    const std::string label = std::to_string(idx + 1) + ") " + m_question.answers[i];
    m_answer_item_indices.push_back(static_cast<int>(m_items.size()));
    add_entry(label, [this, idx]() { answer(idx); });
  }
  add_hl();
  m_status_item_index = static_cast<int>(m_items.size());
  add_inactive(_("Choose the answer (keys 1-4 or click)"));
  on_window_resize();
}

void
MathQuizMenu::menu_action(MenuItem&)
{
  // Answers are handled via per-entry callbacks.
}

void
MathQuizMenu::process_action(const MenuAction& action)
{
  if (m_finished)
    return;

  if (m_answered)
  {
    const bool ready_to_close = (g_real_time >= m_close_time) ||
      (action == MenuAction::HIT && (g_real_time - m_answer_time) >= DISMISS_GRACE_SEC);
    if (ready_to_close)
      finish();
    return;
  }

  // Prevent held/tapped Jump or Action mid-stomp from immediately submitting.
  if (action == MenuAction::HIT && (g_real_time - m_open_time) < INPUT_LOCK_SEC)
    return;

  Menu::process_action(action);
}

void
MathQuizMenu::event(const SDL_Event& ev)
{
  if (m_finished)
    return;

  if (m_answered)
  {
    if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT &&
        (g_real_time - m_answer_time) >= DISMISS_GRACE_SEC)
    {
      finish();
    }
    return;
  }

  const bool input_locked = (g_real_time - m_open_time) < INPUT_LOCK_SEC;

  if (ev.type == SDL_MOUSEBUTTONDOWN && ev.button.button == SDL_BUTTON_LEFT && input_locked)
    return;

  if (ev.type == SDL_KEYDOWN && !ev.key.repeat && !input_locked)
  {
    int shortcut = -1;
    switch (ev.key.keysym.sym)
    {
      case SDLK_1: case SDLK_KP_1: shortcut = 0; break;
      case SDLK_2: case SDLK_KP_2: shortcut = 1; break;
      case SDLK_3: case SDLK_KP_3: shortcut = 2; break;
      case SDLK_4: case SDLK_KP_4: shortcut = 3; break;
      default: break;
    }
    if (shortcut >= 0 && shortcut < static_cast<int>(m_question.answers.size()))
    {
      answer(shortcut);
      return;
    }
  }

  Menu::event(ev);
}

void
MathQuizMenu::answer(int index)
{
  if (m_answered)
    return;
  m_answered = true;
  m_answer_time = g_real_time;
  m_answer_elapsed = std::max(0.0f, m_answer_time - m_open_time);
  m_was_correct = (index == m_question.correct_index);

  const Color green(0.25f, 1.0f, 0.35f);
  const Color red(1.0f, 0.35f, 0.35f);
  const Color warm_orange(1.0f, 0.6f, 0.25f);

  // Highlight the correct option (and mark wrong pick in red if incorrect).
  if (m_question.correct_index >= 0 &&
      m_question.correct_index < static_cast<int>(m_answer_item_indices.size()))
  {
    const int item_idx = m_answer_item_indices[static_cast<size_t>(m_question.correct_index)];
    MenuItem& correct_item = get_item(item_idx);
    correct_item.set_text(std::to_string(m_question.correct_index + 1) + ") " +
                          m_question.answers[static_cast<size_t>(m_question.correct_index)] +
                          "  [OK]");
    correct_item.set_text_color(green);
    m_active_item = item_idx;
  }

  if (!m_was_correct && index >= 0 && index < static_cast<int>(m_answer_item_indices.size()))
  {
    const int wrong_idx = m_answer_item_indices[static_cast<size_t>(index)];
    MenuItem& wrong_item = get_item(wrong_idx);
    wrong_item.set_text(std::to_string(index + 1) + ") " +
                        m_question.answers[static_cast<size_t>(index)] +
                        "  [X]");
    wrong_item.set_text_color(red);
  }

  if (m_status_item_index >= 0 && m_status_item_index < static_cast<int>(m_items.size()))
  {
    MenuItem& status = get_item(m_status_item_index);
    if (m_was_correct)
    {
      if (m_answer_elapsed <= QUICK_ANSWER_SEC)
        status.set_text(_("Correct! Quick Thinker! (+10 bonus coins)"));
      else
        status.set_text(_("Correct! Great job!"));
      status.set_text_color(green);
    }
    else
    {
      status.set_text(std::string(_("Almost! The right answer is ")) +
                      std::to_string(m_question.correct_value));
      status.set_text_color(warm_orange);
    }
  }

  if (SoundManager::current())
  {
    SoundManager::current()->play(m_was_correct ? "sounds/excellent.wav" : "sounds/flop.ogg");
  }

  m_close_time = m_answer_time + (m_was_correct ? CORRECT_FEEDBACK_SEC : WRONG_FEEDBACK_SEC);
  on_window_resize();
}

void
MathQuizMenu::finish()
{
  if (m_finished)
    return;
  m_finished = true;
  const bool correct = m_was_correct;
  const float elapsed = m_answer_elapsed;
  // Copy callback before popping (this may be destroyed).
  auto cb = m_on_answered;
  MenuManager::instance().pop_menu(true);
  if (cb)
    cb(correct, elapsed);
}
