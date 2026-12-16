#include "station_tree.hpp"

#include <stdexcept>
#include <utility>

std::size_t Station::live_count_ = 0;

Station::Station(std::string name, std::string line, std::size_t flow)
    : name_(std::move(name)), line_(std::move(line)), flow_(flow) {
    ++live_count_;
}

Station::Station(const Station& other)
    : name_(other.name_), line_(other.line_), flow_(other.flow_) {
    ++live_count_;
}

Station::Station(Station&& other) noexcept
    : name_(std::move(other.name_)),
      line_(std::move(other.line_)),
      flow_(other.flow_) {
    other.flow_ = 0;
    ++live_count_;
}

Station::~Station() {
    --live_count_;
}

const std::string& Station::name() const noexcept {
    return name_;
}

const std::string& Station::line() const noexcept {
    return line_;
}

std::size_t Station::flow() const noexcept {
    return flow_;
}

std::size_t Station::live_count() noexcept {
    return live_count_;
}

bool operator<(const Station& lhs, const Station& rhs) noexcept {
    return lhs.flow_ < rhs.flow_;
}

bool operator==(const Station& lhs, const Station& rhs) noexcept {
    return lhs.flow_ == rhs.flow_;
}

LineSelector::LineSelector(std::string line) : line_(std::move(line)) {}

bool LineSelector::matches(const Station& station) const {
    return station.line() == line_;
}

bool AllStationsSelector::matches(const Station&) const {
    return true;
}

Selection::Selection()
    : items_(std::make_unique<WeakStation[]>(4)), capacity_(4) {}

Selection::Selection(const Selection& other)
    : items_(other.capacity_ == 0
                 ? nullptr
                 : std::make_unique<WeakStation[]>(other.capacity_)),
      size_(other.size_),
      capacity_(other.capacity_) {
    for (std::size_t i = 0; i < size_; ++i) {
        items_[i] = other.items_[i];
    }
}

Selection& Selection::operator=(const Selection& other) {
    if (this != &other) {
        *this = Selection(other);
    }
    return *this;
}

Selection::Selection(Selection&& other) noexcept
    : items_(std::move(other.items_)),
      size_(std::exchange(other.size_, 0)),
      capacity_(std::exchange(other.capacity_, 0)) {}

Selection& Selection::operator=(Selection&& other) noexcept {
    if (this != &other) {
        items_ = std::move(other.items_);
        size_ = std::exchange(other.size_, 0);
        capacity_ = std::exchange(other.capacity_, 0);
    }
    return *this;
}

void Selection::append(WeakStation station) {
    if (size_ == capacity_) {
        grow();
    }
    items_[size_++] = std::move(station);
}

std::size_t Selection::size() const noexcept {
    return size_;
}

std::size_t Selection::capacity() const noexcept {
    return capacity_;
}

bool Selection::empty() const noexcept {
    return size_ == 0;
}

const Selection::WeakStation& Selection::operator[](std::size_t index) const {
    if (index >= size_) {
        throw std::out_of_range("selection index is out of range");
    }
    return items_[index];
}

void Selection::grow() {
    const std::size_t new_capacity = capacity_ == 0 ? 1 : capacity_ * 2;
    auto new_items = std::make_unique<WeakStation[]>(new_capacity);
    for (std::size_t i = 0; i < size_; ++i) {
        new_items[i] = std::move(items_[i]);
    }
    items_ = std::move(new_items);
    capacity_ = new_capacity;
}

struct StationTree::Node {
    explicit Node(std::shared_ptr<Station> value) : record(std::move(value)) {}

    std::size_t height() const noexcept {
        const std::size_t left_height = left ? left->height() : 0;
        const std::size_t right_height = right ? right->height() : 0;
        return 1 + (left_height > right_height ? left_height : right_height);
    }

    void select(const SelectionCriterion& criterion, Selection& result) const {
        if (left) {
            left->select(criterion, result);
        }
        if (criterion.matches(*record)) {
            result.append(record);
        }
        if (right) {
            right->select(criterion, result);
        }
    }

    std::shared_ptr<Station> record;
    std::unique_ptr<Node> left;
    std::unique_ptr<Node> right;
};

StationTree::StationTree() = default;

StationTree::StationTree(StationTree&& other) noexcept
    : root_(std::move(other.root_)),
      size_(std::exchange(other.size_, 0)) {}

StationTree& StationTree::operator=(StationTree&& other) noexcept {
    if (this != &other) {
        root_ = std::move(other.root_);
        size_ = std::exchange(other.size_, 0);
    }
    return *this;
}

StationTree::~StationTree() = default;

// Возвращаем ссылку на владельца узла или на свободное место для вставки.
std::unique_ptr<StationTree::Node>& StationTree::position(const Station& key) noexcept {
    auto* slot = &root_;
    while (*slot) {
        auto& node = **slot;
        if (key == *node.record) break;
        slot = key < *node.record ? &node.left : &node.right;
    }
    return *slot;
}

bool StationTree::insert(const Station& station) {
    auto& slot = position(station);
    if (slot) return false;

    slot = std::make_unique<Node>(std::make_shared<Station>(station));
    ++size_;
    return true;
}

std::weak_ptr<Station> StationTree::find(const Station& key) const noexcept {
    const Node* current = root_.get();
    while (current != nullptr) {
        if (key == *current->record) {
            return current->record;
        }
        current = key < *current->record
                      ? current->left.get()
                      : current->right.get();
    }
    return {};
}

bool StationTree::remove(const Station& key) noexcept {
    auto& current = position(key);
    if (!current) {
        return false;
    }

    // Сначала забираем узел: его дети остаются живы при переносе владения.
    auto removed = std::move(current);
    if (!removed->left) {
        current = std::move(removed->right);
    } else if (!removed->right) {
        current = std::move(removed->left);
    } else {
        auto* successor = &removed->right;
        while ((*successor)->left) {
            successor = &(*successor)->left;
        }
        auto next = std::move(*successor);
        removed->record = std::move(next->record);
        *successor = std::move(next->right);
        current = std::move(removed);
    }
    --size_;
    return true;
}

std::size_t StationTree::size() const noexcept {
    return size_;
}

std::size_t StationTree::height() const noexcept {
    return root_ ? root_->height() : 0;
}

Selection StationTree::select(const SelectionCriterion& criterion) const {
    Selection result;
    if (root_) {
        root_->select(criterion, result);
    }
    return result;
}
