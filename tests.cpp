#include "station_tree.hpp"

#include <gtest/gtest.h>

#include <utility>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <vector>

static_assert(!std::is_copy_constructible_v<StationTree>);
static_assert(!std::is_copy_assignable_v<StationTree>);
static_assert(std::is_move_constructible_v<StationTree>);

namespace {

Station key(std::size_t flow) {
    return Station("", "", flow);
}

StationTree make_tree() {
    StationTree tree;
    EXPECT_TRUE(tree.insert(Station("D", "Red", 40)));
    EXPECT_TRUE(tree.insert(Station("B", "Blue", 20)));
    EXPECT_TRUE(tree.insert(Station("F", "Red", 60)));
    EXPECT_TRUE(tree.insert(Station("A", "Blue", 10)));
    EXPECT_TRUE(tree.insert(Station("C", "Red", 30)));
    EXPECT_TRUE(tree.insert(Station("E", "Blue", 50)));
    EXPECT_TRUE(tree.insert(Station("G", "Red", 70)));
    return tree;
}

std::vector<std::size_t> flows(const Selection& selection) {
    std::vector<std::size_t> result;
    for (std::size_t i = 0; i < selection.size(); ++i) {
        const auto station = selection[i].lock();
        if (station) {
            result.push_back(station->flow());
        }
    }
    return result;
}

}  // namespace

TEST(StationTreeTest, DuplicateKeyIsRejected) {
    StationTree tree;
    EXPECT_EQ(tree.height(), 0U);
    EXPECT_TRUE(tree.find(key(10)).expired());
    EXPECT_TRUE(tree.insert(Station("First", "Red", 10)));
    EXPECT_EQ(tree.height(), 1U);
    EXPECT_EQ(tree.size(), 1U);
    EXPECT_FALSE(tree.insert(Station("Duplicate", "Blue", 10)));
    EXPECT_EQ(tree.size(), 1U);
}

TEST(StationTreeTest, FindReturnsRecordStoredInTree) {
    StationTree tree;
    ASSERT_TRUE(tree.insert(Station("Actual", "Red", 10)));
    const auto found = tree.find(key(10)).lock();
    ASSERT_NE(found, nullptr);
    EXPECT_EQ(found->name(), "Actual");
    EXPECT_EQ(found->line(), "Red");
}

TEST(StationTreeTest, HeightIsCorrectForSeveralLevels) {
    StationTree tree = make_tree();
    EXPECT_EQ(tree.height(), 3U);
}

TEST(StationTreeTest, LineSelectionIsInAscendingKeyOrder) {
    StationTree tree = make_tree();
    const LineSelector selector("Red");
    const auto selected = tree.select(selector);
    EXPECT_EQ(flows(selected), (std::vector<std::size_t>{30, 40, 60, 70}));
}

TEST(StationTreeTest, EmptySelectionWhenNoRecordMatches) {
    StationTree tree = make_tree();
    const LineSelector selector("Green");
    const auto selected = tree.select(selector);
    EXPECT_TRUE(selected.empty());
    EXPECT_EQ(selected.size(), 0U);
}

TEST(StationTreeTest, SelectionDoesNotChangeTree) {
    StationTree tree = make_tree();
    const auto size_before = tree.size();
    const auto height_before = tree.height();
    const auto order_before = flows(tree.select(AllStationsSelector{}));
    const LineSelector selector("Red");
    EXPECT_EQ(tree.select(selector).size(), 4U);
    ASSERT_EQ(order_before.size(), 7U);
    for (std::size_t i = 7; i > 0; --i) {
        EXPECT_EQ(order_before[i - 1], 10 * i);
    }
    EXPECT_EQ(tree.size(), size_before);
    EXPECT_EQ(tree.height(), height_before);
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})), order_before);
}

TEST(StationTreeTest, RemoveLeaf) {
    StationTree tree = make_tree();
    EXPECT_TRUE(tree.remove(key(10)));
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})),
              (std::vector<std::size_t>{20, 30, 40, 50, 60, 70}));
    EXPECT_EQ(tree.size(), 6U);
}

TEST(StationTreeTest, RemoveNodeWithOneChild) {
    StationTree tree;
    ASSERT_TRUE(tree.insert(Station("D", "Red", 40)));
    ASSERT_TRUE(tree.insert(Station("B", "Blue", 20)));
    ASSERT_TRUE(tree.insert(Station("A", "Red", 10)));
    EXPECT_TRUE(tree.remove(key(20)));
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})),
              (std::vector<std::size_t>{10, 40}));
    EXPECT_EQ(tree.size(), 2U);
}

TEST(StationTreeTest, RemoveRootWithDeepSuccessorAndRightChild) {
    StationTree tree;
    for (std::size_t flow : {40U, 20U, 80U, 60U, 70U}) {
        ASSERT_TRUE(tree.insert(Station("Station", "Red", flow)));
    }
    ASSERT_TRUE(tree.remove(key(40)));
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})),
              (std::vector<std::size_t>{20, 60, 70, 80}));
    EXPECT_EQ(tree.size(), 4U);
}

TEST(StationTreeTest, RemoveMissingKeyDoesNotChangeSize) {
    StationTree tree = make_tree();
    EXPECT_FALSE(tree.remove(key(999)));
    EXPECT_EQ(tree.size(), 7U);
}

TEST(StationTreeTest, RemovedRecordExpiresInOldSelection) {
    StationTree tree;
    ASSERT_TRUE(tree.insert(Station("A", "Red", 10)));
    const LineSelector selector("Red");
    const auto selected = tree.select(selector);
    ASSERT_EQ(selected.size(), 1U);
    const auto before = Station::live_count();
    EXPECT_TRUE(tree.remove(key(10)));
    EXPECT_EQ(Station::live_count(), before - 1);
    EXPECT_TRUE(tree.find(key(10)).expired());
    EXPECT_EQ(selected.size(), 1U);
    EXPECT_TRUE(selected[0].expired());
}

TEST(SelectionTest, CopyAssignmentKeepsIndependentStorage) {
    StationTree tree = make_tree();
    const Selection original = tree.select(AllStationsSelector{});
    Selection copied;
    copied = original;
    EXPECT_NE(&copied[0], &original[0]);
    copied.append({});
    EXPECT_EQ(original.size(), 7U);
    ASSERT_TRUE(tree.remove(key(10)));
    EXPECT_TRUE(original[0].expired());
    EXPECT_TRUE(copied[0].expired());
}

TEST(SelectionTest, MoveLeavesSourceEmpty) {
    StationTree tree = make_tree();
    const AllStationsSelector selector;
    Selection source = tree.select(selector);
    const auto before = flows(source);
    Selection destination(std::move(source));
    EXPECT_EQ(flows(destination), before);
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.size(), 0U);
    EXPECT_EQ(destination.size(), 7U);
}

TEST(StationTreeTest, SelectionExpiresAfterTreeDestruction) {
    Selection selection;
    {
        StationTree tree = make_tree();
        selection = tree.select(AllStationsSelector{});
    }
    EXPECT_EQ(Station::live_count(), 0U);
    for (std::size_t i = 0; i < selection.size(); ++i) {
        EXPECT_TRUE(selection[i].expired());
    }
}
