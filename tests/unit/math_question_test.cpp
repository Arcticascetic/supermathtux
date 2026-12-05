// SuperMathTux: sanity and coverage tests for MathQuestion::generate().
#include <cassert>
#include <cctype>
#include <iostream>
#include <string>
#include <vector>

#include "math/random.hpp"
#include "supertux/math_question.hpp"

static std::vector<int> extract_numbers(const std::string& text)
{
  std::vector<int> nums;
  size_t i = 0;
  while (i < text.size())
  {
    if (std::isdigit(static_cast<unsigned char>(text[i])))
    {
      int val = 0;
      while (i < text.size() && std::isdigit(static_cast<unsigned char>(text[i])))
      {
        val = val * 10 + (text[i] - '0');
        ++i;
      }
      nums.push_back(val);
    }
    else
    {
      ++i;
    }
  }
  return nums;
}

int main()
{
  gameRandom.seed(42);
  const int samples_per_grade = 2000;

  for (int grade = 1; grade <= 6; ++grade)
  {
    const int max_add = (grade <= 1) ? 10 : ((grade <= 4) ? 100 : 1000);
    int word_receive = 0;
    int word_give_away = 0;
    int word_missing_give = 0;
    int word_mult = 0;
    int word_div = 0;
    int symbolic_arith = 0;
    int missing_num = 0;
    int sequence = 0;
    int bigger_smaller = 0;
    int even_odd = 0;

    for (int i = 0; i < samples_per_grade; ++i)
    {
      MathQuestion q = MathQuestion::generate(grade);
      assert(q.answers.size() == 4);
      assert(q.correct_index >= 0 && q.correct_index < 4);
      assert(q.answers[static_cast<size_t>(q.correct_index)] == std::to_string(q.correct_value));
      // Answers must be unique.
      for (size_t a = 0; a < q.answers.size(); ++a)
        for (size_t b = a + 1; b < q.answers.size(); ++b)
          assert(q.answers[a] != q.answers[b]);
      assert(!q.question_text.empty());
      // Grades 1-4 must not contain negative answers.
      if (grade <= 4)
      {
        assert(q.correct_value >= 0);
        for (const auto& ans : q.answers)
          assert(!ans.empty() && ans[0] != '-');
      }

      const std::string& t = q.question_text;
      if (t.find("What comes next?") == 0)
      {
        ++sequence;
      }
      else if (t.find("Which number is bigger") == 0 || t.find("Which number is smaller") == 0)
      {
        ++bigger_smaller;
      }
      else if (t.find("Which number is even") == 0 || t.find("Which number is odd") == 0)
      {
        ++even_odd;
      }
      else if (t.find('?') != std::string::npos && t.find(" = ") != std::string::npos)
      {
        ++missing_num;
      }
      else if (t.find("What is ") == 0)
      {
        ++symbolic_arith;
      }
      else
      {
        // Word problem: verify no zero operands and verify answer math & grade limits.
        auto nums = extract_numbers(t);
        assert(nums.size() == 2);
        assert(nums[0] >= 1 && nums[1] >= 1);

        if (t.find("friend gave") != std::string::npos)
        {
          ++word_receive;
          assert(nums[0] <= max_add && nums[1] <= max_add);
          assert(q.correct_value == nums[0] + nums[1]);
        }
        else if (t.find("gave some to") != std::string::npos)
        {
          ++word_missing_give;
          assert(nums[0] <= max_add && nums[1] <= max_add);
          assert(nums[0] > nums[1]);
          assert(q.correct_value == nums[0] - nums[1]);
        }
        else if (t.find("gave ") != std::string::npos)
        {
          ++word_give_away;
          assert(nums[0] <= max_add && nums[1] <= max_add);
          assert(nums[0] >= nums[1]);
          assert(q.correct_value == nums[0] - nums[1]);
        }
        else if (t.find("from each of ") != std::string::npos)
        {
          ++word_mult;
          assert(grade >= 3);
          assert(q.correct_value == nums[0] * nums[1]);
        }
        else if (t.find("share them equally among ") != std::string::npos)
        {
          ++word_div;
          assert(grade >= 4);
          assert(nums[0] % nums[1] == 0);
          assert(q.correct_value == nums[0] / nums[1]);
        }
        else
        {
          assert(false && "Unrecognized word problem format");
        }
      }
    }

    const int word_total = word_receive + word_give_away + word_missing_give + word_mult + word_div;
    const int arith_total = symbolic_arith + word_total;

    // All grade-appropriate word problems and puzzle types must appear.
    assert(word_receive > 0);
    assert(word_give_away > 0);
    assert(word_missing_give > 0);
    if (grade >= 3)
      assert(word_mult > 0);
    if (grade >= 4)
      assert(word_div > 0);
    assert(symbolic_arith > 0);
    assert(missing_num > 0);
    assert(sequence > 0);
    assert(bigger_smaller > 0);
    assert(even_odd > 0);

    // Arithmetic share should be ~80% and word-problem share ~40% (no zero fallbacks).
    assert(arith_total >= samples_per_grade * 75 / 100);
    assert(arith_total <= samples_per_grade * 85 / 100);
    assert(word_total >= samples_per_grade * 35 / 100);
    assert(word_total <= samples_per_grade * 45 / 100);
  }
  std::cout << "math_question_test passed" << std::endl;
  return 0;
}
