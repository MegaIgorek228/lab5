#include "station_tree.hpp"

#include <gtest/gtest.h>

#include <algorithm>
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
        const auto station = selection.lock(i);
        if (station) {
            result.push_back(station->flow());
        }
    }
    return result;
}

}  // namespace

TEST(StationTest, StoresAllFields) {
    const Station station("Парк культуры", "Сокольническая", 85000);
    EXPECT_EQ(station.name(), "Парк культуры");
    EXPECT_EQ(station.line(), "Сокольническая");
    EXPECT_EQ(station.flow(), 85000U);
}

TEST(StationTest, ComparisonUsesOnlyFlow) {
    const Station first("A", "Red", 10);
    const Station second("B", "Blue", 10);
    EXPECT_FALSE(first < second);
    EXPECT_FALSE(second < first);
    EXPECT_TRUE(first == second);
}

TEST(StationTest, LessThanComparesFlow) {
    const Station first("A", "Red", 10);
    const Station second("B", "Blue", 20);
    EXPECT_TRUE(first < second);
    EXPECT_FALSE(second < first);
}

TEST(StationTest, LiveCounterTracksConstructionAndDestruction) {
    const auto initial = Station::live_count();
    {
        Station first("A", "Red", 10);
        Station second(first);
        EXPECT_EQ(Station::live_count(), initial + 2);
    }
    EXPECT_EQ(Station::live_count(), initial);
}

TEST(StationTreeTest, InsertIncreasesSize) {
    StationTree tree;
    EXPECT_TRUE(tree.insert(Station("A", "Red", 10)));
    EXPECT_EQ(tree.size(), 1U);
}

TEST(StationTreeTest, DuplicateKeyIsRejected) {
    StationTree tree;
    EXPECT_TRUE(tree.insert(Station("First", "Red", 10)));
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

TEST(StationTreeTest, MissingKeyReturnsEmptyWeakPointer) {
    StationTree tree = make_tree();
    EXPECT_TRUE(tree.find(key(999)).expired());
}

TEST(StationTreeTest, EmptyTreeHasZeroHeight) {
    const StationTree tree;
    EXPECT_EQ(tree.height(), 0U);
}

TEST(StationTreeTest, LeafHasHeightOne) {
    StationTree tree;
    ASSERT_TRUE(tree.insert(Station("A", "Red", 10)));
    EXPECT_EQ(tree.height(), 1U);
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

TEST(StationTreeTest, AllStationsSelectorReturnsEveryRecord) {
    StationTree tree = make_tree();
    const AllStationsSelector selector;
    const auto selected = tree.select(selector);
    EXPECT_EQ(selected.size(), 7U);
    EXPECT_EQ(flows(selected), (std::vector<std::size_t>{10, 20, 30, 40, 50, 60, 70}));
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
    static_cast<void>(tree.select(selector));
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

TEST(StationTreeTest, RemoveNodeWithTwoChildren) {
    StationTree tree = make_tree();
    EXPECT_TRUE(tree.remove(key(20)));
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})),
              (std::vector<std::size_t>{10, 30, 40, 50, 60, 70}));
    EXPECT_EQ(tree.size(), 6U);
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
    EXPECT_TRUE(tree.remove(key(10)));
    EXPECT_EQ(selected.size(), 1U);
    EXPECT_TRUE(selected[0].expired());
}

TEST(StationTreeTest, RemovingTwoChildNodeExpiresRemovedRecordOnly) {
    StationTree tree = make_tree();
    const auto removed = tree.find(key(20));
    const auto successor = tree.find(key(30));
    ASSERT_TRUE(tree.remove(key(20)));
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    ASSERT_NE(successor.lock(), nullptr);
    EXPECT_EQ(successor.lock()->flow(), 30U);
}

TEST(StationTreeTest, RemovingRecordDecreasesLiveCounterByOne) {
    const auto initial = Station::live_count();
    {
        StationTree tree;
        ASSERT_TRUE(tree.insert(Station("A", "Red", 10)));
        EXPECT_EQ(Station::live_count(), initial + 1);
        EXPECT_TRUE(tree.remove(key(10)));
        EXPECT_EQ(Station::live_count(), initial);
    }
    EXPECT_EQ(Station::live_count(), initial);
}

TEST(StationTreeTest, MovingTreeLeavesSourceEmpty) {
    StationTree source = make_tree();
    StationTree destination(std::move(source));
    EXPECT_EQ(source.size(), 0U);
    EXPECT_EQ(source.height(), 0U);
    EXPECT_EQ(destination.size(), 7U);
}

TEST(StationTreeTest, MoveAssignmentTransfersTree) {
    StationTree source = make_tree();
    StationTree destination;
    destination = std::move(source);
    EXPECT_EQ(source.size(), 0U);
    EXPECT_EQ(destination.size(), 7U);
}

TEST(SelectionTest, CapacityDoublesWhenFull) {
    StationTree tree;
    for (std::size_t i = 0; i < 5; ++i) {
        ASSERT_TRUE(tree.insert(Station("Station", "Red", i + 1)));
    }
    const AllStationsSelector selector;
    const auto selected = tree.select(selector);
    EXPECT_EQ(selected.size(), 5U);
    EXPECT_GE(selected.capacity(), 8U);
}

TEST(SelectionTest, CopyOwnsAnIndependentArray) {
    StationTree tree = make_tree();
    const AllStationsSelector selector;
    const Selection original = tree.select(selector);
    const Selection copied(original);
    EXPECT_NE(&copied[0], &original[0]);
    EXPECT_EQ(copied.size(), original.size());
    EXPECT_EQ(flows(copied), flows(original));
}

TEST(SelectionTest, MoveLeavesSourceEmpty) {
    StationTree tree = make_tree();
    const AllStationsSelector selector;
    Selection source = tree.select(selector);
    Selection destination(std::move(source));
    EXPECT_TRUE(source.empty());
    EXPECT_EQ(source.size(), 0U);
    EXPECT_EQ(destination.size(), 7U);
}

TEST(StationTreeTest, DestroyingTreeReleasesAllRecords) {
    const auto initial = Station::live_count();
    {
        StationTree tree = make_tree();
        EXPECT_EQ(Station::live_count(), initial + 7);
    }
    EXPECT_EQ(Station::live_count(), initial);
}

TEST(StationTreeTest, RemoveRootWithImmediateSuccessorAndRightChild) {
    StationTree tree;
    ASSERT_TRUE(tree.insert(Station("Root", "Red", 20)));
    ASSERT_TRUE(tree.insert(Station("Left", "Blue", 10)));
    ASSERT_TRUE(tree.insert(Station("Next", "Red", 30)));
    ASSERT_TRUE(tree.insert(Station("Right", "Blue", 40)));
    const auto removed = tree.find(key(20));
    const auto successor = tree.find(key(30));
    ASSERT_TRUE(tree.remove(key(20)));
    EXPECT_TRUE(removed.expired());
    EXPECT_FALSE(successor.expired());
    EXPECT_TRUE(tree.find(key(20)).expired());
    EXPECT_EQ(flows(tree.select(AllStationsSelector{})),
              (std::vector<std::size_t>{10, 30, 40}));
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

TEST(SelectionTest, MoveAssignmentAllowsReusingSource) {
    StationTree tree = make_tree();
    Selection source = tree.select(AllStationsSelector{});
    Selection destination;
    destination = std::move(source);
    EXPECT_EQ(destination.size(), 7U);
    EXPECT_TRUE(source.empty());
    source.append({});
    EXPECT_EQ(source.size(), 1U);
}

TEST(SelectionTest, InvalidIndexThrows) {
    const Selection selection;
    EXPECT_THROW(static_cast<void>(selection[0]), std::out_of_range);
}

TEST(StationTreeTest, EmptyTreeSelectionIsEmpty) {
    const StationTree tree;
    EXPECT_TRUE(tree.select(AllStationsSelector{}).empty());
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

TEST(StationTreeTest, SelectionCanBeReadInReverseOrder) {
    const StationTree tree = make_tree();
    const auto selection = tree.select(AllStationsSelector{});
    std::vector<std::size_t> reverse;
    for (std::size_t i = selection.size(); i > 0; --i) {
        reverse.push_back(selection.lock(i - 1)->flow());
    }
    EXPECT_EQ(reverse, (std::vector<std::size_t>{70, 60, 50, 40, 30, 20, 10}));
}
