// clang-format off
// RUN: %libomp-compile
// RUN: %libomp-run | FileCheck %s
// RUN: env KMP_BLOCKTIME=0 %libomp-run | FileCheck %s
// RUN: env KMP_BLOCKTIME=infinite %libomp-run | FileCheck %s
// REQUIRES: ompt
// UNSUPPORTED: gcc-4, gcc-5, gcc-6, gcc-7
// clang-format on

// The end events of the implicit barrier at the end of a parallel region must
// be dispatched on a worker thread when the barrier is over, not when the
// worker is released for the next parallel region. A worker that has left the
// barrier is idle, and the idle time must not be reported as barrier time.
//
// The master thread runs serial code after the parallel region. The end events
// of the worker (codeptr_ra is NULL on workers) have to show up before that.

#include "callback.h"
#include <omp.h>
#include <unistd.h>

int main() {
  int x = 0;

#pragma omp parallel num_threads(2)
  {
#pragma omp atomic
    x++;
  }

  // The worker is idle here.
  sleep(1);
  printf("SERIAL_CODE_AFTER_PARALLEL\n");

  // The worker is released from the idle state for this region.
#pragma omp parallel num_threads(2)
  {
#pragma omp atomic
    x++;
  }

  // clang-format off
  // Check if libomp supports the callbacks for this test.
  // CHECK-NOT: {{^}}0: Could not register callback 'ompt_callback_sync_region'
  // CHECK-NOT: {{^}}0: Could not register callback 'ompt_callback_sync_region_wait'

  // CHECK: 0: NULL_POINTER=[[NULL:.*$]]

  // worker thread: implicit barrier at the end of the first parallel region
  // CHECK: {{^}}[[THREAD_ID:[0-9]+]]: ompt_event_barrier_implicit_parallel_begin: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_wait_barrier_implicit_parallel_begin: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_wait_barrier_implicit_parallel_end: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_barrier_implicit_parallel_end: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]

  // only now the master thread continues with the serial code
  // CHECK: {{^}}SERIAL_CODE_AFTER_PARALLEL

  // worker thread: second parallel region
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_barrier_implicit_parallel_begin: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_wait_barrier_implicit_parallel_begin: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_wait_barrier_implicit_parallel_end: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // CHECK: {{^}}[[THREAD_ID]]: ompt_event_barrier_implicit_parallel_end: parallel_id={{[0-f]+}}, task_id={{[0-f]+}}, codeptr_ra=[[NULL]]
  // clang-format on

  return 0;
}
