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
    local_count = global_count / world_size;
  }

  // Broadcast local_count value from rank 0 to all processes
  const int rc_bcast = MPI_Bcast(&local_count, 1, MPI_INT, 0, MPI_COMM_WORLD);
  exit_on_fail(rc_bcast);

  // Allocate a local_data vector for each process
  auto local_data = std::vector<chem::molecule>(local_count);


  // Scatter the molecules from rank 0 to all processes
  const int bytes_per_proc = local_count * static_cast<int>(sizeof(chem::molecule));
  void* recvbuf = static_cast<void*>(local_data.data());
  void* sendbuf = nullptr;

  if (world_rank == 0) {
    sendbuf = static_cast<void*>(data.data());
  }

  const int rc_scatter = MPI_Scatter(
      sendbuf,                      // sendbuf (only valid on root)
      bytes_per_proc,               // sendcount (in bytes)
      MPI_BYTE,                     // sendtype
      recvbuf,                      // recvbuf
      bytes_per_proc,               // recvcount (in bytes)
      MPI_BYTE,                     // recvtype
      0,                            // root
      MPI_COMM_WORLD);
  exit_on_fail(rc_scatter);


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


  // Every process selects its local num_output best molecules
  std::size_t local_top = std::min(static_cast<std::size_t>(num_output), local_data.size());
  if (local_top > 0) {
    std::partial_sort(std::begin(local_data),
                      std::begin(local_data) + local_top,
                      std::end(local_data)); // lower indexes better molecules
    local_data.resize(local_top);
  } else {
    local_data.clear();
  }


  // Tree reduction con MPI_Send / MPI_Recv following this schema:
  // 
  // step = 1: 1->0, 3->2, 5->4, ...
  // step = 2: 2->0, 6->4, ...
  // step = 4: 4->0, ...
  for (int step = 1; step < world_size; step *= 2) {

    // Divides processes into groups in which one process will send, one will receive and the others will be idle
    int group = world_rank / step;

    // Even group: receivers (if a partner exists)
    if (group % 2 == 0) {
      int partner = world_rank + step;

      // Wait for data from the partner only if it exists
      if (partner < world_size) {
        // Receive count and data from partner
        int recv_count = 0;
        int rc_recv_cnt = MPI_Recv(&recv_count, 1, MPI_INT, partner, 0, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        exit_on_fail(rc_recv_cnt);

        std::vector<chem::molecule> recv_buf(static_cast<std::size_t>(recv_count));
        int rc_recv_buf = MPI_Recv(static_cast<void*>(recv_buf.data()),
                                   recv_count * static_cast<int>(sizeof(chem::molecule)),
                                   MPI_BYTE,
                                   partner,
                                   1,
                                   MPI_COMM_WORLD,
                                   MPI_STATUS_IGNORE);
        exit_on_fail(rc_recv_buf);

        // Join the received data with the local one and select the best num_output molecules
        local_data.insert(local_data.end(), recv_buf.begin(), recv_buf.end());
        std::size_t new_k = std::min(static_cast<std::size_t>(num_output), local_data.size());
        
        if (new_k > 0) {
          std::partial_sort(std::begin(local_data),
                            std::begin(local_data) + new_k,
                            std::end(local_data));
          local_data.resize(new_k);
        } else {
          local_data.clear();
        }
      }
    }

    // Odd group: senders
    else {
      int partner = world_rank - step;

      // Send count and data to partner (which always exists because its rank is lower)
      const int send_count = static_cast<int>(local_data.size());
      int rc_send_cnt = MPI_Send(&send_count, 1, MPI_INT, partner, 0, MPI_COMM_WORLD);
      exit_on_fail(rc_send_cnt);

      int rc_send_buf = MPI_Send(static_cast<void*>(local_data.data()),
                                 send_count * static_cast<int>(sizeof(chem::molecule)),
                                 MPI_BYTE,
                                 partner,
                                 1,
                                 MPI_COMM_WORLD);
      exit_on_fail(rc_send_buf);

      // After sending the data, this process can exit the loop
      break;
    }
  }




  //==---------------------------------------------------------------------------------------------------==//
  // OUTPUT PHASE
  //==---------------------------------------------------------------------------------------------------==//
  // The process with the output must call this function to display the data. The validator will use those
  // lines to check whether the application provides the correct answer.

  // Sincronize all processes before printing the output
  std::cout << std::flush;
  MPI_Barrier(MPI_COMM_WORLD);

  if (world_rank == 0) {
    print_data(local_data);
  }

  // clear the MPI environment
  const int rc_finalize = MPI_Finalize();
  exit_on_fail(rc_finalize);

  // if we reach this point, everything is fine
  return EXIT_SUCCESS;
}
