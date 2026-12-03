// C.04.4.2 2.3.3 [C7] (version applying from 1 February 2026), round 7 of 7.
// Player 3 receives the bye (3.1: eligible, lowest score, most games, lowest
// rank). Player 1 (5 points) floats into the bracket {1, 2, 4, 5, 6} (3.5
// points), whose only possible pairs all include 5. 9 can only meet 4, so
// 4-5 breaks [C4]; 2-5 and 6-5 both float 1 and two players with 3.5 points
// ([C5] and [C6] equal). The next bracket adds 7 (3 points): after 6-5 it
// is {1, 2, 4, 7} and must pair 2-7 and float 1 (5 points), since 1-7 leaves
// 2 without opponent; after 2-5 it is {1, 4, 6, 7}, pairs 1-7 and floats 4
// and 6 (3.5 points). [C7] takes 2-5. The earlier code paired 6-5.
// Colours: absolute or stronger preferences decide every pair (5.2.2,
// 5.2.3).
void TEST_FUNCTION(const testing::Context &context)
{
  auto output_filename = STRINGIFY(TEST_ID) ".output";
  testing::run(
    context.exe_path.string()
    + " --burstein "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + (context.data_folder_path / output_filename).string());
  testing::assert_file_content_matches(
    context.data_folder_path / output_filename,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}
