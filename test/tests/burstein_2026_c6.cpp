// C.04.4.2 2.3.2 [C6] (version applying from 1 February 2026), round 3 of 5,
// the first round after the seeding rounds. Player 1 (2 points) floats into
// the bracket {1, 2, 3, 4}. 5 and 6 have met, so two players of the bracket
// must float down to them ([C4]) and the bracket has one pair ([C5]): 1-3
// (floaters 2 and 4, scores 1 and 1), 2-3 or 2-4 (floaters 1 and another,
// scores 2 and 1). [C6] takes 1-3; then 2-6 and 4-5 are the only pairs left.
// The earlier code floated player 1 again (1-6). Colours: 1 and 3 have the
// same history and the higher ranked 1 gets White (5.2.5); likewise 2 gets
// Black against 6; 4 and 5 get their preferences (5.2.2).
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
