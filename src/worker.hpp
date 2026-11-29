#ifndef BLOCKHEADS_SRC_WORKER_HPP_
#define BLOCKHEADS_SRC_WORKER_HPP_

namespace blockheads {

class Worker {
public:
    void Initialize() noexcept;
    bool IsInitialized() const noexcept;

private:
    bool initialized_ = false;
};

}  // namespace blockheads

#endif  // BLOCKHEADS_SRC_WORKER_HPP_
