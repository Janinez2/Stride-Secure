# Lab Notebook

## Week of 8/31 - RFA
      meet team, look for potential projects
      interest in medical/healthcare related project
      good split of experience between group
## Week of 9/7 - Project Proposal
      decide between pitched projects:
      most interesting -> Stride Secure - device meant to aid walker users to determine if use is correct
                                          project w/ med students
                                          sensor and data heavy

      preliminary call with Stride Secure team -> intros + selected to work with them
          very small time period between meeting selection and project approval deadline

      work on project approval -> read over Stride Secure team's proposal to understand their project
                                  not very engineering oriented, but still helpful for context and intent

## Week of 9/14 - First TA Meeting
    met with TA
              got info about soldering assignment
    worked on soldering assignment
              tried hand soldering components
                    good practice but horrible experience
              learned to use reflow oven and stencil to make it much easier
            
## Week of 9/21 - Machine Shop Discussion + Component Selection
    talked to Gregg at the machine shop about our project and how we might need an enclosure from them that can attaach to a walker
    begin selecting components
                    STM32U073RCT6 processor with great flash storage and lots of gpios
                    BMI323 imu/gyroscope for speed and angular 
                    HC-SR04 ultrasonic sensor for distance
                    

## Week of 9/28 - PCB Design
    draw schematic and route board
      remember small details: bypass caps, proper communication protocols between ICs, etc.
    submit PCB for order

## Week of 10/5 - Design Review
    present to Prof and TA
      no big pieces of feedback about current design choices or complexity

    submit 2nd PCB iteration
        need 2nd PCB iteration in case the first does not work
        clean up routing, change some components that have questionable lead times

## Week of 10/12 - Design Review
    breadboard demo with just an arduino and ultrasonic sensor
        led into another design review
            told our project isn't "electrically complex" enough
            improve complexity by adding a more complicated power management system

## Week of 10/19 - begin finalizing BOM to order parts
    use BOM from KiCAD designs to place orders, probably shouldve ordered sooner
      cross reference with whats available at school
          STM only available from questionable sources? from hong kong or new zealand only???
            might have to make another PCB w/ different processor incase this one doesn't arrive
          lots of parts available at supply center

    first round of PCBs have allegedly arrived, but can't find ours
    talked to TA, said that our order didn't make it into the school's order
      have to wait for our 2nd pcb to arrive

## Week of 10/26 - New PCB, 2nd Round Missing
    design new PCB for electrical complexity
      most changes are to power management system, handled by Nicki, not me
        just need to make sure any changes connected to the rest of the schematic are to proper gpios in schematic
    place this order
    2nd round PCBs arrive, still cannot find ours
      same issue as first one somehow

## Week of 11/2 - Progress Demo/Reports
    progress demo -> cant show any form of PCB since we still haven't received ours cause of the order issues
    demonstrating on a dev board with both IMU and ultrasonic sensor

## Week of 11/9 - New PCB
    new PCB design with different processor in case STM doesn't arrive in time
    order independently of school
      using ESP32-S3-WROOM-1-N16 instead of STM32U073RCT6
        Janine has more familiar programming experience
        readily available through the school

## Week of 11/16 - PCBs Finally Arrive
      parts are arriving
      realized we forgot to order a power jack -> ordered 
      new PCBs arrive from class order AND our independent order
      
## Week of 11/30 - Final Demo
      Solder new PCBs
      Functionality Issues:
         D+ and D- pins are swapped on the STM PCB
         enable pin isn't properly connected on ESP PCB
      Need to scramble to get a functional working prototype for Final Demo
        Use dev board that was used for our testing
        Use the sensors off-board as intended, but attached to the devboard
        demonstrate nearly full functionality without PCB
          cant use speaker since the audio amplifier is surface mount component on PCBs that don't work

        had some issues with ultrasonic sensor reliability
          some software issues
          clothing materials played a surprisingly noticeable role
            worked fine for me in jeans but showed more sporadic distances with other materials

        feedback during report:
          use another sensor
          why no temperature or laser based sensor?
          
      
## Week of 12/7 - Final Presentation
      presentation feedback mostly about using additional sensors and whether fall detection cues would occur early enough
