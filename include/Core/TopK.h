#pragma once

// Giữ K phần tử tốt nhất bằng max-heap: gốc là phần tử TỆ NHẤT đang giữ.
// LÝ DO CHỌN: chỉ cần K gợi ý, không cần sắp xếp toàn bộ M ứng viên.
// push: O(log K); lấy kết quả: O(K log K); bộ nhớ: O(K).
// Better(a, b) trả về true nếu a tốt hơn b.
template <typename T, int K, typename Better>
class TopK {
    static_assert(K > 0, "K phai lon hon 0");

public:
    void push(const T& value) {
        if (size_ < K) {
            items_[size_] = value;
            siftUp(size_++);
        } else if (better_(value, items_[0])) {
            items_[0] = value;
            siftDown(0);
        }
    }

    int size() const { return size_; }

    // Lấy dần phần tử tệ nhất và ghi từ cuối mảng, nên out tốt nhất đứng đầu.
    int extractSorted(T (&out)[K]) {
        const int count = size_;
        while (size_ > 0) {
            out[size_ - 1] = items_[0];
            items_[0] = items_[--size_];
            siftDown(0);
        }
        return count;
    }

private:
    T items_[K];
    int size_ = 0;
    Better better_;

    void swapItems(int a, int b) {
        T temp = items_[a];
        items_[a] = items_[b];
        items_[b] = temp;
    }

    void siftUp(int i) {
        while (i > 0) {
            const int parent = (i - 1) / 2;
            if (!better_(items_[parent], items_[i])) return;
            swapItems(parent, i);
            i = parent;
        }
    }

    void siftDown(int i) {
        while (true) {
            int worst = i;
            const int left = 2 * i + 1;
            const int right = left + 1;
            if (left < size_ && better_(items_[worst], items_[left])) worst = left;
            if (right < size_ && better_(items_[worst], items_[right])) worst = right;
            if (worst == i) return;
            swapItems(i, worst);
            i = worst;
        }
    }
};
