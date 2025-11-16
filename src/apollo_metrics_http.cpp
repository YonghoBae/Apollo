// src/apollo_metrics_http.cpp
#include "apollo_metrics.h"

#include <sstream>
#include <string>

namespace apollo_metrics {

/**
 * @brief Prometheus text exposition 포맷으로 문자열 구성
 */
std::string render_prometheus_metrics() {
  auto data = ApolloMetrics::instance().snapshot();

  std::ostringstream body;
  body.setf(std::ios::fixed);
  body.precision(6);

  body << "# HELP apollo_periodic_ms Apollo periodic timing metrics\n";
  body << "# TYPE apollo_periodic_ms summary\n";

  for (const auto& [key, m] : data) {
    if (m.count == 0) continue;

    body << "apollo_periodic_ms_sum{metric=\"" << key << "\"} "
         << m.sum_ms << "\n";

    body << "apollo_periodic_ms_count{metric=\"" << key << "\"} "
         << m.count << "\n";

    body << "apollo_periodic_ms_max{metric=\"" << key << "\"} "
         << m.max_ms << "\n";
  }

  return body.str();
}

}  // namespace apollo_metrics
