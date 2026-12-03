// C.04.4.2 2.3.4 [C8] (version applying from 1 February 2026), round 6 of 7.
// 1 and 2 (3.5 points) have met each other and 6 and 8 (3 points), so all
// four float into the bracket of 4 and 5 (2 points). 3 can only meet 1 or 6,
// 7 only 2 or 8 ([C4]), which leaves two pairings with two pairs and
// floaters of the same scores ([C5], [C6]) and the same next bracket ([C7]):
// 1-4 and 8-5 (1 and 4 both prefer White) or 2-4 and 6-5 (every preference
// granted). [C8] takes 2-4 and 6-5; then 1-3 and 7-8. The earlier code
// paired 1-4. Colours: 1 and 3 have the same history, the higher ranked 1
// gets White (5.2.5); 7 and 8 last differed when 7 had Black (5.2.4).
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
