// src/apollo_metrics.cpp
#include "apollo_metrics.h"

namespace apollo_metrics {

ApolloMetrics& ApolloMetrics::instance() {
  static ApolloMetrics inst;  //프로세스 내 싱글톤
  return inst;
}

void ApolloMetrics::update_summary(const std::string& key,
                                   double /*min_ms*/,
                                   double max_ms,
                                   double avg_ms) {
  if (key.empty()) return;

  std::lock_guard<std::mutex> lock(mutex_);
  auto& metric = summaries_[key];

  //평균값들을 계속 더해감 → 나중에 sum/count 로 평균, rate 계산 가능
  metric.sum_ms.fetch_add(avg_ms, std::memory_order_relaxed);
  metric.count.fetch_add(1, std::memory_order_relaxed);
  atomic_max(metric.max_ms, max_ms);
}

std::map<std::string, SummarySnapshot> ApolloMetrics::snapshot() const {
  std::lock_guard<std::mutex> lock(mutex_);
  std::map<std::string, SummarySnapshot> copy;

  for (const auto& [key, m] : summaries_) {
    SummarySnapshot s;
    s.sum_ms = m.sum_ms.load(std::memory_order_relaxed);
    s.count  = m.count.load(std::memory_order_relaxed);
    s.max_ms = m.max_ms.load(std::memory_order_relaxed);
    copy.emplace(key, s);
  }

  return copy;
}

}  // namespace apollo_metrics
