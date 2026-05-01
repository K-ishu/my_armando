#include <chrono>
#include <memory>
#include <string>
#include <vector>
#include <sstream>

#include "rclcpp/rclcpp.hpp"
#include "sensor_msgs/msg/joint_state.hpp"
#include "std_msgs/msg/float64_multi_array.hpp"
#include "trajectory_msgs/msg/joint_trajectory.hpp"
#include "trajectory_msgs/msg/joint_trajectory_point.hpp"

using namespace std::chrono_literals;

class ArmControllerNode : public rclcpp::Node
{
public:
  ArmControllerNode() : Node("arm_controller_node"), command_index_(0)
  {
    controller_type_ = this->declare_parameter<std::string>("controller_type", "position");

    joint_names_ = {"j0", "j1", "j2", "j3"};

    commands_ = {
      {0.0, 0.75, -0.75, 0.0},
      {0.0, -0.75, 0.75, 0.0},
      {0.0, -0.75, 0.75, -0.5},
      {0.0, -0.75, 0.75, 0.5}
    };

    joint_state_subscriber_ = this->create_subscription<sensor_msgs::msg::JointState>(
      "/joint_states",
      10,
      std::bind(&ArmControllerNode::joint_state_callback, this, std::placeholders::_1)
    );

    position_publisher_ = this->create_publisher<std_msgs::msg::Float64MultiArray>(
      "/position_controller/commands",
      10
    );

    trajectory_publisher_ = this->create_publisher<trajectory_msgs::msg::JointTrajectory>(
      "/joint_trajectory_controller/joint_trajectory",
      10
    );

    timer_ = this->create_wall_timer(
      3s,
      std::bind(&ArmControllerNode::publish_command, this)
    );

    RCLCPP_INFO(this->get_logger(), "Arm controller node started.");
    RCLCPP_INFO(this->get_logger(), "Selected controller type: %s", controller_type_.c_str());
  }

private:
  void joint_state_callback(const sensor_msgs::msg::JointState::SharedPtr msg)
  {
    std::stringstream ss;
    ss << "Current joint positions: ";

    for (size_t i = 0; i < msg->name.size(); ++i) {
      ss << msg->name[i] << "=";

      if (i < msg->position.size()) {
        ss << msg->position[i];
      } else {
        ss << "nan";
      }

      if (i + 1 < msg->name.size()) {
        ss << ", ";
      }
    }

    RCLCPP_INFO_THROTTLE(
      this->get_logger(),
      *this->get_clock(),
      2000,
      "%s",
      ss.str().c_str()
    );
  }

  void publish_command()
  {
    const auto & target = commands_[command_index_];

    if (controller_type_ == "position") {
      auto msg = std_msgs::msg::Float64MultiArray();
      msg.data = target;
      position_publisher_->publish(msg);

      RCLCPP_INFO(
        this->get_logger(),
        "Published position command %zu: [%.2f, %.2f, %.2f, %.2f]",
        command_index_,
        target[0], target[1], target[2], target[3]
      );
    }
    else if (controller_type_ == "trajectory") {
      auto trajectory_msg = trajectory_msgs::msg::JointTrajectory();
      trajectory_msg.joint_names = joint_names_;

      trajectory_msgs::msg::JointTrajectoryPoint point;
      point.positions = target;
      point.time_from_start = rclcpp::Duration::from_seconds(2.0);

      trajectory_msg.points.push_back(point);
      trajectory_publisher_->publish(trajectory_msg);

      RCLCPP_INFO(
        this->get_logger(),
        "Published trajectory command %zu: [%.2f, %.2f, %.2f, %.2f]",
        command_index_,
        target[0], target[1], target[2], target[3]
      );
    }
    else {
      RCLCPP_ERROR(
        this->get_logger(),
        "Invalid controller_type: %s. Use 'position' or 'trajectory'.",
        controller_type_.c_str()
      );
      return;
    }

    command_index_ = (command_index_ + 1) % commands_.size();
  }

  std::string controller_type_;
  size_t command_index_;

  std::vector<std::string> joint_names_;
  std::vector<std::vector<double>> commands_;

  rclcpp::Subscription<sensor_msgs::msg::JointState>::SharedPtr joint_state_subscriber_;
  rclcpp::Publisher<std_msgs::msg::Float64MultiArray>::SharedPtr position_publisher_;
  rclcpp::Publisher<trajectory_msgs::msg::JointTrajectory>::SharedPtr trajectory_publisher_;
  rclcpp::TimerBase::SharedPtr timer_;
};

int main(int argc, char ** argv)
{
  rclcpp::init(argc, argv);
  rclcpp::spin(std::make_shared<ArmControllerNode>());
  rclcpp::shutdown();
  return 0;
}
