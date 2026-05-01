# My Armando - Robotics Lab 2025 Homework 1

This repository contains the implementation of Homework 1 for the Robotics Lab 2025 course.

The project simulates the 4-DOF Armando robotic manipulator in ROS 2 and Gazebo. It includes RViz visualization, primitive collision boxes, ROS 2 Control integration, a camera sensor, and a C++ controller node for position and trajectory commands.

## Tested Environment

- Ubuntu 22.04
- ROS 2 Humble
- Gazebo / Ignition Gazebo
- ros_gz_sim
- ros_gz_bridge
- gz_ros2_control

## Repository Structure

my_armando/
- armando_description/
  - launch/armando_display.launch.py
  - config/standing.rviz
  - meshes/
  - urdf/arm.urdf
  - urdf/armando.urdf.xacro
  - urdf/armando_hardware_interface.xacro

- armando_gazebo/
  - launch/armando_world.launch.py
  - config/armando_controllers.yaml
  - urdf/armando_camera.xacro

- armando_controller/
  - launch/arm_controller.launch.py
  - src/arm_controller_node.cpp
  - CMakeLists.txt
  - package.xml

## Required Dependencies

Install the required packages:

    sudo apt update

    sudo apt install -y \
      ros-humble-ros-gz-sim \
      ros-humble-ros-gz-bridge \
      ros-humble-gz-ros2-control \
      ros-humble-ros2-controllers \
      ros-humble-ros2controlcli \
      ros-humble-xacro \
      ros-humble-joint-state-publisher \
      ros-humble-joint-state-publisher-gui \
      ros-humble-robot-state-publisher \
      ros-humble-rviz2 \
      ros-humble-rqt-image-view

## Build Instructions

Place the repository inside a ROS 2 workspace:

    mkdir -p ~/ros2_ws/src
    cd ~/ros2_ws/src
    git clone <YOUR_REPOSITORY_URL> my_armando

Build:

    cd ~/ros2_ws
    colcon build --symlink-install
    source install/setup.bash

## 1. Visualize Armando in RViz

Run:

    ros2 launch armando_description armando_display.launch.py

This launch file starts:

- robot_state_publisher
- joint_state_publisher_gui
- rviz2

The RViz configuration file automatically loads the RobotModel display.

To visualize collision boxes, enable:

    RobotModel > Collision Enabled

## 2. Spawn Armando in Gazebo with Position Controller

Run:

    ros2 launch armando_gazebo armando_world.launch.py controller_type:=position

Check active controllers:

    ros2 control list_controllers

Expected controllers:

    joint_state_broadcaster     active
    position_controller         active

Check hardware interfaces:

    ros2 control list_hardware_interfaces

Send a manual position command:

    ros2 topic pub --once /position_controller/commands std_msgs/msg/Float64MultiArray "{data: [0.0, 0.75, -0.75, 0.0]}"

## 3. Camera Sensor

The robot includes a camera attached to base_link with a fixed camera_joint.

Run Gazebo:

    ros2 launch armando_gazebo armando_world.launch.py controller_type:=position

Check camera topics:

    ros2 topic list | grep camera

Expected topics:

    /camera
    /camera_info

Check camera information:

    ros2 topic echo /camera_info --once

View the camera image:

    ros2 run rqt_image_view rqt_image_view

Then select:

    /camera

## 4. Arm Controller Node - Position Mode

Run Gazebo with the position controller:

    ros2 launch armando_gazebo armando_world.launch.py controller_type:=position

In another terminal:

    source ~/ros2_ws/install/setup.bash
    ros2 launch armando_controller arm_controller.launch.py controller_type:=position

The node subscribes to:

    /joint_states

and publishes position commands to:

    /position_controller/commands

## 5. Arm Controller Node - Trajectory Mode

Run Gazebo with the trajectory controller:

    ros2 launch armando_gazebo armando_world.launch.py controller_type:=trajectory

Check controllers:

    ros2 control list_controllers

Expected controller:

    joint_trajectory_controller    active

In another terminal:

    source ~/ros2_ws/install/setup.bash
    ros2 launch armando_controller arm_controller.launch.py controller_type:=trajectory

The node publishes trajectory commands to:

    /joint_trajectory_controller/joint_trajectory

## Useful Verification Commands

    ros2 topic list | grep -E "joint_states|position_controller|trajectory|camera"

    ros2 control list_controllers

    ros2 control list_hardware_interfaces

## Notes

The Gazebo launch file follows the structure suggested by the ROS 2 URDF tutorial. It loads the robot description, starts Gazebo through ros_gz_sim, and spawns the Armando robot using the ros_gz_sim create executable.

The robot description was converted to Xacro to support ROS 2 Control and sensor integration. Collision meshes were replaced with primitive box geometries to approximate the bounding boxes of the visual STL meshes.
