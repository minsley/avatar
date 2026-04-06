#include <Servo.h>
#include <Arduino.h>

int thumbSlack = 40;
int thumbMin = 200;
int thumbMax = 300;

int indexSlack = 0;
int indexMin = 85;
int indexMax = 300;

int middleSlack = 30;
int middleMin = 100;
int middleMax = 300;

int ringSlack = 0;
int ringMin = 110;
int ringMax = 300;

int pinkySlack = 0;
int pinkyMin = 90;
int pinkyMax = 300;

int wristSlack = 150;
int wristMin = 0;
int wristMax = 300;

int cycleDelay = 2000;

Servo servothumb;          // Define thumb servo
Servo servoindex;          // Define index servo
Servo servomiddle;
Servo servoring;
Servo servopinky;
Servo servowrist;
//Servo servobiceps;
//Servo servorotate;
//Servo servoshoulder;
//Servo servoomoplat;
//Servo servoneck;
Servo servorothead;

// pdi-6225mg-300
int deg2us(int val) {
    return map(val, 0, 300, 500, 2500);
}

// Motion to set the servo into "virtual" 0 position: alltovirtual
void allToMin() {
    servothumb.writeMicroseconds(deg2us(thumbMin));
    servoindex.writeMicroseconds(deg2us(indexMin));
    servomiddle.writeMicroseconds(deg2us(middleMin));
    servoring.writeMicroseconds(deg2us(ringMin));
    servopinky.writeMicroseconds(deg2us(pinkyMin));
//  servowrist.writeMicroseconds(deg2us(wristMin));
//  servobiceps.write(0);
//  servorotate.write(20);    //Never less then (20 degree)
//  servoshoulder.write(30);  //Never less then (30 degree)
//  servoomoplat.write(10);   //Never less then (10 degree)
//  servoneck.write(0);
//  servorothead.write(0);
}

void cycleToMin() {
    servothumb.writeMicroseconds(deg2us(thumbMin));
    delay(cycleDelay);
    servoindex.writeMicroseconds(deg2us(indexMin));
    delay(cycleDelay);
    servomiddle.writeMicroseconds(deg2us(middleMin));
    delay(cycleDelay);
    servoring.writeMicroseconds(deg2us(ringMin));
    delay(cycleDelay);
    servopinky.writeMicroseconds(deg2us(pinkyMin));
    delay(cycleDelay);
//  servowrist.writeMicroseconds(deg2us(wristMin));
//  delay(cycleDelay);
}

// Motion to set the servo into "rest" position: alltorest
void allToSlack() {
    servothumb.writeMicroseconds(deg2us(thumbSlack));
    servoindex.writeMicroseconds(deg2us(indexSlack));
    servomiddle.writeMicroseconds(deg2us(middleSlack));
    servoring.writeMicroseconds(deg2us(ringSlack));
    servopinky.writeMicroseconds(deg2us(pinkySlack));
    servowrist.writeMicroseconds(deg2us(wristSlack));
//  servobiceps.write(0);
//  servorotate.write(90);    //Never less then (20 degree)
//  servoshoulder.write(30);  //Never less then (30 degree)
//  servoomoplat.write(10);   //Never less then (10 degree)
//  servoneck.write(90);
//  servorothead.write(90);
}

void cycleToSlack() {
    servothumb.writeMicroseconds(deg2us(thumbSlack));
    delay(cycleDelay);
    servoindex.writeMicroseconds(deg2us(indexSlack));
    delay(cycleDelay);
    servomiddle.writeMicroseconds(deg2us(middleSlack));
    delay(cycleDelay);
    servoring.writeMicroseconds(deg2us(ringSlack));
    delay(cycleDelay);
    servopinky.writeMicroseconds(deg2us(pinkySlack));
    delay(cycleDelay);
    servowrist.writeMicroseconds(deg2us(wristSlack));
    delay(cycleDelay);
}



// Motion to set the servo into "max" position: alltomax
void allToMax() {
    servothumb.writeMicroseconds(deg2us(thumbMax));
    servoindex.writeMicroseconds(deg2us(indexMax));
    servomiddle.writeMicroseconds(deg2us(middleMax));
    servoring.writeMicroseconds(deg2us(ringMax));
    servopinky.writeMicroseconds(deg2us(pinkyMax));
//  servowrist.writeMicroseconds(deg2us(wristMax));
//  servobiceps.write(85);      //Never more then (85 or 90degree)
//  servorotate.write(110);     //Never more then (110 degree)
//  servoshoulder.write(130);   //Never more then (130 degree)
//  servoomoplat.write(70);     //Never more then (70 degree)
//  servoneck.write(180);
//  servorothead.write(180);

}

void cycleToMax() {
    servothumb.writeMicroseconds(deg2us(thumbMax));
    delay(cycleDelay);
    servoindex.writeMicroseconds(deg2us(indexMax));
    delay(cycleDelay);
    servomiddle.writeMicroseconds(deg2us(middleMax));
    delay(cycleDelay);
    servoring.writeMicroseconds(deg2us(ringMax));
    delay(cycleDelay);
    servopinky.writeMicroseconds(deg2us(pinkyMax));
    delay(cycleDelay);
//  servowrist.writeMicroseconds(deg2us(wristMax));
//  delay(cycleDelay);
}

void setup() {
    servothumb.attach(2, 500, 2500);  // Set thumb servo to digital pin 2
    servoindex.attach(3, 500, 2500);
    servomiddle.attach(4, 500, 2500);
    servoring.attach(5, 500, 2500);
    servopinky.attach(6, 500, 2500);
    servowrist.attach(7, 500, 2500);
//  servobiceps.attach(8);
//  servorotate.attach(9);
//  servoshoulder.attach(10);
//  servoomoplat.attach(11);
//  servoneck.attach(12);
  servorothead.attach(13, 500, 2500);
}

void loop() {
//    allToMin();
//    delay(3000);
//    allToMax();
//    delay(3000);
    servorothead.write(0); // 6221-180s require normal control
    delay(3000);
    servorothead.write(90);
    delay(3000);
    servorothead.write(180);
    delay(3000);
}
