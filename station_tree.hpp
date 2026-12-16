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

    const std::string& name() const noexcept;
    const std::string& line() const noexcept;
    std::size_t flow() const noexcept;
    static std::size_t live_count() noexcept;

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
    virtual bool matches(const Station& station) const = 0;
};

class LineSelector final : public SelectionCriterion {
public:
    explicit LineSelector(std::string line);
    bool matches(const Station& station) const override;

private:
    std::string line_;
};

class AllStationsSelector final : public SelectionCriterion {
public:
    bool matches(const Station& station) const override;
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
    std::size_t size() const noexcept;
    std::size_t capacity() const noexcept;
    bool empty() const noexcept;
    const WeakStation& operator[](std::size_t index) const;

private:
    void grow();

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

    bool insert(const Station& station);
    std::weak_ptr<Station> find(const Station& key) const noexcept;
    bool remove(const Station& key) noexcept;
    std::size_t size() const noexcept;
    std::size_t height() const noexcept;
    Selection select(const SelectionCriterion& criterion) const;

private:
    struct Node;
    std::unique_ptr<Node>& position(const Station& key) noexcept;
    std::unique_ptr<Node> root_;
    std::size_t size_ = 0;
};
