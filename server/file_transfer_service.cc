#include "file_transfer_service.h"
#include <fstream>
#include <iostream>

trpc::Status FileTransferServiceImpl::UploadFile(const trpc::ServerContextPtr &context,
                                                 trpc::stream::StreamReader<trpc::exp::FileChunk> &stream,
                                                 trpc::exp::UploadResponse *response)
{
  std::cout << "服务端收到一个文件上传请求" << std::endl;

  // 1. 准备接收文件
  const std::string output_filename = "received_file.txt";
  std::ofstream output_file(output_filename, std::ios::binary);

  if (!output_file.is_open())
  {
    std::cerr << "服务端错误: 无法创建文件 " << output_filename << std::endl;
    response->set_success(false);
    response->set_message("Server error: cannot create file.");
    return trpc::Status(trpc::TrpcRetCode::TRPC_SERVER_SYSTEM_ERR, "Cannot create output file");
  }

  trpc::exp::FileChunk chunk;
  size_t total_bytes_received = 0;

  // 2. 完善：循环读取客户端发来的数据流（添加错误处理）
  while (true)
  {
    auto read_status = stream.Read(&chunk);

    if (read_status.OK())
    {
      // 成功读取到数据块
      // 3. 完善：将接收到的数据块写入文件（添加写入检查）
      if (!chunk.data().empty())
      {
        output_file.write(chunk.data().c_str(), chunk.data().length());
        if (!output_file.good())
        {
          std::cerr << "服务端错误: 写入文件失败" << std::endl;
          response->set_success(false);
          response->set_message("Server error: file write failed");
          return trpc::Status(trpc::TrpcRetCode::TRPC_SERVER_SYSTEM_ERR, "File write failed");
        }
        total_bytes_received += chunk.data().length();
      }
    }
    else if (read_status.StreamEof())
    {
      // 流正常结束（客户端调用了 WritesDone）
      break;
    }
    else
    {
      // 读取过程中发生错误
      std::cerr << "服务端错误: 读取流数据失败: " << read_status.ErrorMessage() << std::endl;
      response->set_success(false);
      response->set_message("Server error: stream read failed");
      return trpc::Status(trpc::TrpcRetCode::TRPC_STREAM_READ_ERROR, "Stream read failed");
    }
  }

  // 4. 关闭文件并准备响应
  output_file.close();
  std::cout << "服务端文件接收完毕，总共接收 " << total_bytes_received << " 字节" << std::endl;

  // 5. 完善：设置成功的响应
  response->set_success(true);
  response->set_message("文件接收完毕并成功保存，共接收 " + std::to_string(total_bytes_received) + " 字节");

  return trpc::Status::OK;
}