#include "../src/HistoryStream.h"
#include <iostream>
#include <sstream>

FlashFS LittleFS;
int main(int argc, char **argv) {
  assert(argc == 2);
  setenv("TZ", "EET-2EEST,M3.5.0/3,M10.5.0/4", 1);
  tzset();
  LittleFS.mount(argv[1]);
  HistoryManager history;
  history.begin(true, false);
  InverterData data;
  data.v[LoadW] = 3600;
  tm start{};
  start.tm_year = 126;
  start.tm_mon = 2;
  start.tm_mday = 26;
  start.tm_isdst = -1;
  uint32_t epoch = mktime(&start);
  for (uint32_t ms = 0; ms <= 604800000; ms += 3000)
    history.tick(ms, epoch + ms / 1000, &data);
  assert(history.count == 10080);
  for (unsigned i = 1; i < LoopTrace::Count; ++i) {
    auto stage = static_cast<LoopTrace::Stage>(i);
    auto marker = LoopTrace::encode(stage);
    assert(LoopTrace::decode(marker) == stage);
    assert(LoopTrace::decode(marker ^ 1) == LoopTrace::Unknown);
  }
  HistoryStream stream;
  std::string reference;
  for (bool daily : {false,true}) {
    std::string bytes;
    nowMs = 0;
    stream.start({&bytes}, history, !daily, epoch, epoch+604800, 1,
                 (1UL<<LoadWh) | (1UL<<ChargeWh), daily);
    for (nowMs=0; stream.active && nowMs<100000; ++nowMs)
      stream.tick(history);
    assert(!stream.active);
    if (!daily) reference=bytes;
    std::istringstream response(bytes);
    std::string row;
    while (getline(response,row) && row!="\r") {}
    getline(response,row);
    assert(row.find(daily?"load_wh_sum":"utc,local")!=std::string::npos);
    unsigned n=0, minutes=0;
    while (getline(response,row)) {
      if (daily) {
        unsigned stamp, count;
        double wh;
        assert(sscanf(row.c_str(),"%u,%u,%lf",&stamp,&count,&wh)==3);
        assert(count==(n==3 ? 1380u : n==7 ? 60u : 1440u));
        assert(wh==count*60 && row.substr(row.size()-5)==",,,,0");
        minutes+=count;
      } else {
        assert(std::stoul(row)==epoch+(n+1)*60);
        assert(std::count(row.begin(),row.end(),',')==columnCount+2);
      }
      ++n;
    }
    assert(daily ? n==8 && minutes==10080 : n==10080);
    std::cout << "PASS " << n << " rows, " << bytes.size() << " bytes\n";
  }
  // Force a time slice after every record and alternate a CSV and a chart.
  HistoryStream chart;
  std::string full, graph;
  mockStepUs = 1000;
  mockUs = UINT32_MAX-1700;
  nowMs = 0;
  stream.start({&full},history,true,epoch,epoch+604800,1,0);
  chart.start({&graph},history,false,epoch,epoch+604800,240,1UL<<AverageLoad,false,true);
  for (; nowMs < 100000 && (stream.active || chart.active); ++nowMs) {
    if (nowMs%2) stream.tick(history);
    else chart.tick(history);
  }
  assert(!stream.active && !chart.active && full==reference);
  assert(nowMs>=2*10080);
  assert(graph.find("last_timestamp")!=std::string::npos);
  std::istringstream groups(graph);
  std::string line;
  while (getline(groups,line) && line!="\r") {}
  getline(groups,line);
  unsigned covered=0;
  while (getline(groups,line)) {
    unsigned stamp,count;
    assert(sscanf(line.c_str(),"%u,%u",&stamp,&count)==2);
    covered+=count;
  }
  assert(covered==10080);
  std::cout<<"PASS simultaneous full CSV and chart with 1 ms slices, RTC markers\n";
  mockStepUs=0;
  HistoryManager shortRun;
  shortRun.begin(true, true);
  for (uint32_t ms = 0; ms <= 420000; ms += 3000) {
    data.v[LoadW] = ms >= 240000 && ms < 300000 ? NAN : 3600;
    shortRun.tick(ms, epoch + ms / 1000 + (ms >= 180000 ? 90 : 0), &data);
  }
  std::string bytes;
  stream.start({&bytes}, shortRun, false, epoch, epoch+520, 1, 1UL<<AverageLoad, false, true);
  for (unsigned n=0; stream.active && n<100; ++n, ++nowMs)
    stream.tick(shortRun);
  assert(!stream.active);
  std::istringstream response(bytes);
  std::string row;
  while (getline(response,row) && row!="\r") {}
  getline(response,row);
  assert(row.find(",last_timestamp")!=std::string::npos);
  for (auto [first,last] : {std::pair{60u,120u}, {270u,330u}, {390u,390u}, {450u,510u}}) {
    assert(getline(response,row));
    assert(std::stoul(row)==epoch+first);
    assert(std::stoul(row.substr(row.rfind(',')+1))==epoch+last);
    assert((row.find(",,,,0,")!=std::string::npos)==(first==390));
  }
  assert(!getline(response,row));
  std::cout << "PASS gap inside bucket and missing load sample\n";
}
