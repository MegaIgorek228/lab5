#pragma once

#include <cstddef>
#include <memory>
#include <string>

class Station {
public:
    Station(std::string name = {}, std::string line = {}, std::size_t flow = 0);
    Station(const Station& other);
    Station(Station&& other) noexcept;
    Station& operator=(const Station& other) = default;
    Station& operator=(Station&& other) noexcept = default;
    ~Station();

    [[nodiscard]] const std::string& name() const noexcept;
    [[nodiscard]] const std::string& line() const noexcept;
    [[nodiscard]] std::size_t flow() const noexcept;
    [[nodiscard]] static std::size_t live_count() noexcept;

    friend bool operator<(const Station& lhs, const Station& rhs) noexcept;
    friend bool operator==(const Station& lhs, const Station& rhs) noexcept;

private:
    std::string name_;
    std::string line_;
    std::size_t flow_;
    static std::size_t live_count_;
};

class SelectionCriterion {
public:
    virtual ~SelectionCriterion() = default;
    [[nodiscard]] virtual bool matches(const Station& station) const = 0;
};

class LineSelector final : public SelectionCriterion {
public:
    explicit LineSelector(std::string line);
    [[nodiscard]] bool matches(const Station& station) const override;

private:
    std::string line_;
};

class AllStationsSelector final : public SelectionCriterion {
public:
    [[nodiscard]] bool matches(const Station& station) const override;
};

class Selection {
public:
    using WeakStation = std::weak_ptr<Station>;

    Selection();
    Selection(const Selection& other);
    Selection& operator=(const Selection& other);
    Selection(Selection&& other) noexcept;
    Selection& operator=(Selection&& other) noexcept;
    ~Selection() = default;

    void append(WeakStation station);
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t capacity() const noexcept;
    [[nodiscard]] bool empty() const noexcept;
    [[nodiscard]] const WeakStation& operator[](std::size_t index) const;
    [[nodiscard]] std::shared_ptr<Station> lock(std::size_t index) const;

private:
    void grow();
    void swap(Selection& other) noexcept;

    std::unique_ptr<WeakStation[]> items_;
    std::size_t size_ = 0;
    std::size_t capacity_ = 0;
};

class StationTree {
public:
    StationTree();
    StationTree(const StationTree&) = delete;
    StationTree& operator=(const StationTree&) = delete;
    StationTree(StationTree&& other) noexcept;
    StationTree& operator=(StationTree&& other) noexcept;
    ~StationTree();

    [[nodiscard]] bool insert(const Station& station);
    [[nodiscard]] std::weak_ptr<Station> find(const Station& key) const noexcept;
    [[nodiscard]] bool remove(const Station& key) noexcept;
    [[nodiscard]] std::size_t size() const noexcept;
    [[nodiscard]] std::size_t height() const noexcept;
    [[nodiscard]] Selection select(const SelectionCriterion& criterion) const;

private:
    struct Node;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};
