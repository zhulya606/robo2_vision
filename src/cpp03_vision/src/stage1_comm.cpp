#include "rclcpp/rclcpp.hpp"
#include "opencv2/highgui.hpp"
#include "cv_bridge/cv_bridge.hpp"
#include "sensor_msgs/msg/image.hpp"
#include "sensor_msgs/msg/camera_info.hpp"
#include "geometry_msgs/msg/pose_stamped.hpp"
#include "tf2_geometry_msgs/tf2_geometry_msgs.hpp"
#include "tf2/LinearMath/Matrix3x3.hpp"
#include "rm_interfaces/msg/gimbal_cmd.hpp"
#include "chrono"
#include "cmath"

using namespace std::chrono_literals;

class Listener: public rclcpp::Node{
public:
  Listener(): Node("listener_node_cpp"){
    auto qos = rclcpp::SensorDataQoS();
    RCLCPP_INFO(this->get_logger(), "订阅方已创建！");
  
    sub_image = this->create_subscription<sensor_msgs::msg::Image>("/image_raw", qos, std::bind(&Listener::image_callback, this, std::placeholders::_1));
    sub_camera_info = this->create_subscription<sensor_msgs::msg::CameraInfo>("/camera_info", qos, std::bind(&Listener::camera_info_callback, this, std::placeholders::_1));
    sub_gimbal_ = this->create_subscription<geometry_msgs::msg::PoseStamped>("/gimbal_pose", qos, std::bind(&Listener::gimbal_callback, this, std::placeholders::_1));
    pub_gimbal_ = this->create_publisher<rm_interfaces::msg::GimbalCmd>("/rm_gimbal/cmd", qos);

    last_fps_time_ = this->now();

    timer_turn_ = this->create_wall_timer(100ms, [this](){     //[](){})  lambda表达式，定时器回调函数
      if(turn_step_<6){
      rm_interfaces::msg::GimbalCmd cmd;
      cmd.yaw_diff = 5.0;
      cmd.pitch_diff = 0.0;
      cmd.distance = 3.0;
      pub_gimbal_->publish(cmd);
      turn_step_++;
      RCLCPP_INFO(this->get_logger(), "已发送指令： 左传 %f 度。", cmd.yaw_diff);
      }
      else{
        rm_interfaces::msg::GimbalCmd release;
        release.yaw_diff = 0.0;
        release.pitch_diff = 0.0;
        release.distance = -1.0;
        pub_gimbal_->publish(release);
        RCLCPP_INFO(this->get_logger(), "已发送指令： 释放云台。" );
        timer_turn_->cancel(); }
    });
  };
private:
  void camera_info_callback(const sensor_msgs::msg::CameraInfo::SharedPtr msg){
    //k 是 3x3 行主序数组：k[0]=fx k[2]=cx k[4]=fy k[5]=cy
    RCLCPP_INFO_ONCE(this->get_logger(), 
      "相机内参： fx: %.2f, fy: %.2f, cx: %.2f, cy: %.2f | 分辨率: %ux%u",
      msg->k[0], msg->k[4], msg->k[2], msg->k[5], msg->width, msg->height);
  }
  
  void image_callback(const sensor_msgs::msg::Image::SharedPtr msg){
    cv::Mat frame;
    frame = cv_bridge::toCvCopy(msg, "bgr8")->image;
    frame_count_++;
    auto now_fps_time = this->now();
    double elapsed_time = (now_fps_time - last_fps_time_).seconds();
    if(elapsed_time >= 1.0){
      double fps = frame_count_ / elapsed_time;
      RCLCPP_INFO(this->get_logger(), "FPS: %.1f", fps);
      frame_count_ = 0;
      last_fps_time_ = now_fps_time;
    }
    cv::imshow("image_raw", frame);
    cv::waitKey(1);
  }

  void gimbal_callback(const geometry_msgs::msg::PoseStamped::SharedPtr msg){
    tf2::Quaternion q;
    double roll, pitch, yaw;
    tf2::fromMsg(msg->pose.orientation, q);
    tf2::Matrix3x3(q).getRPY(roll, pitch, yaw);

    double elevation = -pitch;
    
    RCLCPP_INFO_THROTTLE(this->get_logger(), *this->get_clock(), 1000, 
      "云台： yaw=%.2f, pitch=%.2f, elevation=%.2f ", 
      yaw * 180.0 / M_PI, pitch * 180.0 / M_PI, elevation * 180.0 / M_PI);
  }
  int turn_step_ = 0;
  rclcpp::TimerBase::SharedPtr timer_turn_;
  rclcpp::Subscription<sensor_msgs::msg::Image>::SharedPtr sub_image;
  rclcpp::Subscription<sensor_msgs::msg::CameraInfo>::SharedPtr sub_camera_info;
  rclcpp::Subscription<geometry_msgs::msg::PoseStamped>::SharedPtr sub_gimbal_;
  rclcpp::Publisher<rm_interfaces::msg::GimbalCmd>::SharedPtr pub_gimbal_;
  int frame_count_ = 0;
  rclcpp::Time last_fps_time_;
};


int main(int argc, char ** argv)
{
  rclcpp::init(argc,argv);

  rclcpp::spin(std::make_shared<Listener>());

  rclcpp::shutdown();
  return 0;
}
 