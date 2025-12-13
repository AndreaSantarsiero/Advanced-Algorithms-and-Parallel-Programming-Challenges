#include "data.hpp"
#include "process.hpp"

#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <mpi.h>
#include <sstream>

extern "C" {
#include "mpi_error_check.h"
}

extern "C" void topk_merge(void* invec, void* inoutvec, int* len, MPI_Datatype* dtype) {
  auto a = static_cast<chem::molecule*>(invec);
  auto b = static_cast<chem::molecule*>(inoutvec);
  const int K = *len;
  
  std::vector<chem::molecule> result;
  result.reserve(K);
  
  // Two-pointer merge: pick best K from 2K candidates
  int i = 0, j = 0;
  while (result.size() < static_cast<size_t>(K)) {
    if (a[i] < b[j]) {  
      result.push_back(a[i++]);
    } else {
      result.push_back(b[j++]);
    }
  }
  
  std::copy(result.begin(), result.end(), b);
}


int main(int argc, char* argv[]) {

  // initialize the MPI environment
  int provided_thread_level;
  const int rc_init = MPI_Init_thread(&argc, &argv, MPI_THREAD_SINGLE, &provided_thread_level);
  exit_on_fail(rc_init);
  if (provided_thread_level < MPI_THREAD_SINGLE) {
    std::cerr << "Minimum MPI level not satisfied ..." << std::endl;
    std::cerr << "Out of curiosity, which implementation are you using?" << std::endl;
    return EXIT_FAILURE;
  }
  MPI_Datatype MPI_MOLECULE = chem::create_molecule_MPI_type();



  //==---------------------------------------------------------------------------------------------------==//
  // DATA GENERATION PHASE
  //==---------------------------------------------------------------------------------------------------==//
  // This phase aim at generating the dataset to compute. It mimicks the operation of reading molecules from
  // a file and parse them. Leave this section as it is, at the end the process that happen to have rank 0
  // will have all the initialized data.
  // Please, note that the number of molecules comes from a command line argument, so it is known at runtime
  // but YOU CAN ASSUME THAT THEY ARE A MULTIPLE OF THE NUMBER PROCESSSES

  int world_rank = 0;
  const int rc_rank = MPI_Comm_rank(MPI_COMM_WORLD, &world_rank);
  exit_on_fail(rc_rank);
  auto data = std::vector<chem::molecule>{};

  int world_size = 0;
  const int rc_size = MPI_Comm_size(MPI_COMM_WORLD, &world_size);
  exit_on_fail(rc_size);

  // only the rank 0 will generate the data
  if (world_rank == 0) {
    if (argc < 2) {
      std::cerr << "Error: illegal parameter number!" << std::endl;
      std::cout << "Usage:" << std::endl;
      std::cout << "\t" << argv[0] << " num_data" << std::endl;
      return EXIT_FAILURE;
    }
    auto parser   = std::istringstream(argv[1]);
    auto num_data = std::uint32_t{0};
    parser >> num_data;
    if (parser.fail()) {
      std::cerr << "Error: unable to understand the number \"" << argv[1] << '"' << std::endl;
      return EXIT_FAILURE;
    }
    data = chem::generate_data(num_data);
  }




  //==---------------------------------------------------------------------------------------------------==//
  // COMPUTATION PHASE
  //==---------------------------------------------------------------------------------------------------==//
  // You should distribute the computation across all the processes that the user launched. In this skeleton
  // application the rank 0 has all the data and computes all the data. You can use this code to generate the
  // reference data and check if they remain the same while changing the number of processes

  // Calculating the number of molecules each process will handle
  int local_count = 0, global_count = 0;
  if (world_rank == 0) {
    global_count = static_cast<int>(data.size());
  }

  // Broadcast global_count to all processes
  int rc_bcast_global = MPI_Bcast(&global_count, 1, MPI_INT, 0, MPI_COMM_WORLD);
  exit_on_fail(rc_bcast_global);

  // Calculate counts for scatterv (non-uniform distribution)
  std::vector<int> sendcounts(world_size);
  std::vector<int> indexes(world_size);

  int base_count = global_count / world_size;
  int remainder = global_count % world_size;

  for (int i = 0; i < world_size; i++) {
    sendcounts[i] = base_count + (i < remainder ? 1 : 0);
   indexes[i] = (i == 0) ? 0 : indexes[i-1] + sendcounts[i-1];
  }

  local_count = sendcounts[world_rank];

  // Allocate a local_data vector for each process
  auto local_data = std::vector<chem::molecule>(local_count);

  // Use Scatterv instead of Scatter
  const int rc_scatterv = MPI_Scatterv(
      world_rank == 0 ? data.data() : nullptr,  // sendbuf
      sendcounts.data(),                         // sendcounts array
     indexes.data(),                             // displacements array
      MPI_MOLECULE,                              // sendtype
      local_data.data(),                         // recvbuf
      local_count,                               // recvcount
      MPI_MOLECULE,                              // recvtype
      0,                                         // root
      MPI_COMM_WORLD);
  exit_on_fail(rc_scatterv);

  // Each process computes the score for its molecules
  for (auto& molecule: local_data) {
    chem::score(molecule);
  }




  //==---------------------------------------------------------------------------------------------------==//
  // REDUCTION PHASE
  //==---------------------------------------------------------------------------------------------------==//
  // Each process should have the scores of an input subset. The goal of this phase is to perform a reduction
  // and collect in one process the global optimal 1% of molecules. In this skeleton application is trivial
  // since the process with rank 0 has already all the data.

  // Calculating and broadcasting num_output value (1% of global number of molecules, at least 1)
  int num_output = 0;
  if (world_rank == 0) {
    num_output = std::max(static_cast<int>(static_cast<float>(global_count) * 0.01), 1);
  }
  int rc_bcast_num = MPI_Bcast(&num_output, 1, MPI_INT, 0, MPI_COMM_WORLD);
  exit_on_fail(rc_bcast_num);

  // Pad local_data to exactly num_output elements with sentinel values
  std::size_t local_top = std::min(static_cast<std::size_t>(num_output), local_data.size());
  if (local_top > 0) {
    std::partial_sort(std::begin(local_data),
                      std::begin(local_data) + local_top,
                      std::end(local_data));
    local_data.resize(local_top);
  } else {
    local_data.clear();
  }

  // Pad with sentinel molecules (worst possible score) to reach num_output size
  while (local_data.size() < static_cast<size_t>(num_output)) {
    chem::molecule sentinel;
    sentinel.id = 0;
    sentinel.score = -std::numeric_limits<float>::infinity();  // worst possible score
    local_data.push_back(sentinel);
  }
  
  // Create the custom reduction operation
  MPI_Op topk_op;
  const int rc_op_create = MPI_Op_create(topk_merge, 1, &topk_op);  // 1 = commutative
  exit_on_fail(rc_op_create);

  // Prepare buffers for MPI_Reduce
  std::vector<chem::molecule> global_top(num_output);  // only used on rank 0

  // Perform the reduction: all processes send their top K, rank 0 receives the global top K
  const int rc_reduce = MPI_Reduce(
      local_data.data(),           // sendbuf: this process's top K molecules
      global_top.data(),           // recvbuf: receives global top K (only on root)
      num_output,                  // count: K elements
      MPI_MOLECULE,                // datatype: our custom molecule type
      topk_op,                     // op: our custom merge operation
      0,                           // root: rank 0 receives the result
      MPI_COMM_WORLD);             // communicator
  exit_on_fail(rc_reduce);

  // Free the operation
  const int rc_op_free = MPI_Op_free(&topk_op);
  exit_on_fail(rc_op_free);

  // On rank 0, global_top now contains the best num_output molecules
  // Filter out sentinel values
  if (world_rank == 0) {
    global_top.erase(
        std::remove_if(global_top.begin(), global_top.end(),
                       [](const chem::molecule& m) {
                         return m.score == -std::numeric_limits<float>::infinity();
                       }),
        global_top.end());
  }




  //==---------------------------------------------------------------------------------------------------==//
  // OUTPUT PHASE
  //==---------------------------------------------------------------------------------------------------==//
  // The process with the output must call this function to display the data. The validator will use those
  // lines to check whether the application provides the correct answer.

  
  if (world_rank == 0) {
    print_data(global_top);
  }

  // clear the MPI environment
  const int rc_finalize = MPI_Finalize();
  exit_on_fail(rc_finalize);

  // if we reach this point, everything is fine
  return EXIT_SUCCESS;
}