#!/usr/bin/env python3

import asyncio
import aiohttp
import time
import random
from collections import defaultdict

ENDPOINTS = [
    "/api/metrics",
    "/api/cpu",
    "/api/ram",
    "/api/disk",
    "/api/uptime",
    "/api/processes",
    "/api/health"
]

BASE_URL = "http://localhost:8080"
TOTAL_REQUESTS = 1000
CONCURRENT_REQUESTS = 50

async def make_request(session, url, request_id):
    try:
        start_time = time.time()
        async with session.get(url) as response:
            await response.read()
            elapsed = time.time() - start_time
            return {
                "id": request_id,
                "url": url,
                "status": response.status,
                "elapsed": elapsed,
                "success": True
            }
    except Exception as e:
        return {
            "id": request_id,
            "url": url,
            "status": 0,
            "elapsed": 0,
            "success": False,
            "error": str(e)
        }

async def run_stress_test():
    print(f"Starting stress test: {TOTAL_REQUESTS} requests to {BASE_URL}")
    print(f"Concurrent requests: {CONCURRENT_REQUESTS}")
    print(f"Endpoints: {len(ENDPOINTS)}")
    print()
    
    start_time = time.time()
    
    connector = aiohttp.TCPConnector(limit=CONCURRENT_REQUESTS)
    async with aiohttp.ClientSession(connector=connector) as session:
        tasks = []
        for i in range(TOTAL_REQUESTS):
            endpoint = random.choice(ENDPOINTS)
            url = f"{BASE_URL}{endpoint}"
            tasks.append(make_request(session, url, i))
        
        results = await asyncio.gather(*tasks)
    
    total_time = time.time() - start_time
    
    successful = [r for r in results if r["success"]]
    failed = [r for r in results if not r["success"]]
    
    status_codes = defaultdict(int)
    endpoint_stats = defaultdict(lambda: {"count": 0, "total_time": 0})
    
    for r in successful:
        status_codes[r["status"]] += 1
        endpoint_stats[r["url"]]["count"] += 1
        endpoint_stats[r["url"]]["total_time"] += r["elapsed"]
    
    print(f"Total requests:    {TOTAL_REQUESTS}")
    print(f"Successful:        {len(successful)}")
    print(f"Failed:            {len(failed)}")
    print(f"Total time:        {total_time:.2f}s")
    print(f"RPS:               {TOTAL_REQUESTS / total_time:.2f}")
    
    if successful:
        times = [r["elapsed"] for r in successful]
        print(f"Avg response time: {sum(times) / len(times) * 1000:.2f}ms")
        print(f"Min response time: {min(times) * 1000:.2f}ms")
        print(f"Max response time: {max(times) * 1000:.2f}ms")
    
    print("\nStatus codes:")
    for code, count in sorted(status_codes.items()):
        print(f"  {code}: {count}")
    
    print("\nEndpoint statistics:")
    for url, stats in endpoint_stats.items():
        avg_time = stats["total_time"] / stats["count"] * 1000 if stats["count"] > 0 else 0
        print(f"  {url}: {stats['count']} requests, avg {avg_time:.2f}ms")
    
    if failed:
        print("\nFailed requests:")
        for r in failed[:10]:
            print(f"  Request {r['id']}: {r.get('error', 'Unknown error')}")
        if len(failed) > 10:
            print(f"  ... and {len(failed) - 10} more")

if __name__ == "__main__":
    asyncio.run(run_stress_test())