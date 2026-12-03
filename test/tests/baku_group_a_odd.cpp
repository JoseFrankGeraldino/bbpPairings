// C.04.7 (Baku Acceleration Method, applied from 1 February 2026), Article
// 1.2: "The first group (GA) shall contain the first half of the
// participants, rounded up to the nearest even number." With 9 participants
// GA is 1-6 (half is 4.5, the nearest even number up is 6), so round 1 pairs
// 1-4, 5-2, 3-6 with one virtual point, 7-8 without, and 9 gets the bye.
void TEST_FUNCTION(const testing::Context &context)
{
  auto output_filename = STRINGIFY(TEST_ID) ".output";
  testing::run(
    context.exe_path.string()
    + " --dutch "
    + (context.data_folder_path / STRINGIFY(TEST_ID) ".input").string()
    + " -p "
    + output_filename);
  testing::assert_file_content_matches(
    context.data_folder_path / output_filename,
    context.data_folder_path / STRINGIFY(TEST_ID) ".output.expected");
}