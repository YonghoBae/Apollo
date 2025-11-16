// src/apollo_metrics.h
#pragma once

#include <atomic>
#include <cstdint>
#include <map>
#include <mutex>
#include <string>

namespace apollo_metrics {

/**
 * @brief /metrics 응답을 만들 때 사용할 읽기 전용 스냅샷
 */
struct SummarySnapshot {
  double      sum_ms = 0.0;      // avg(ms) 합산 값
  std::uint64_t count = 0;       // 샘플 개수 (콜백 호출 횟수)
  double      max_ms = 0.0;      // 지금까지 관찰한 max 값
};

/**
 * @brief Apollo 프로세스 내에서 메트릭 상태를 관리하는 싱글톤
 */
class ApolloMetrics {
public:
  static ApolloMetrics& instance();

  /**
   * @brief logging.h 에서 콜백으로 호출하는 메서드
   * @param key     메트릭 이름 (ex: "apollo_encode_time_ms")
   * @param min_ms  이번 interval 의 최소값
   * @param max_ms  이번 interval 의 최대값
   * @param avg_ms  이번 interval 의 평균값
   */
  void update_summary(const std::string& key,
                      double min_ms,
                      double max_ms,
                      double avg_ms);

  /**
   * @brief /metrics 렌더링용 스냅샷
   */
  std::map<std::string, SummarySnapshot> snapshot() const;

private:
  ApolloMetrics() = default;
  ~ApolloMetrics() = default;
  ApolloMetrics(const ApolloMetrics&) = delete;
  ApolloMetrics& operator=(const ApolloMetrics&) = delete;

  template <typename T>
  static void atomic_max(std::atomic<T>& target, T value) {
    T old = target.load(std::memory_order_relaxed);
    while (value > old &&
           !target.compare_exchange_weak(
               old, value,
               std::memory_order_relaxed,
               std::memory_order_relaxed)) {
      // CAS 재시도
    }
  }

  // 내부적으로 쓰는 실제 저장 구조체
  struct SummaryMetric {
    std::atomic<double>      sum_ms{0.0};
    std::atomic<std::uint64_t> count{0};
    std::atomic<double>      max_ms{0.0};
  };

  mutable std::mutex mutex_;
  std::map<std::string, SummaryMetric> summaries_;
};

inline void record_summary_metric(const std::string& key,
                                  double min_ms,
                                  double max_ms,
                                  double avg_ms) {
  ApolloMetrics::instance().update_summary(key, min_ms, max_ms, avg_ms);
}

// /metrics 응답 본문을 만들어 반환
std::string render_prometheus_metrics();

}  // namespace apollo_metrics
