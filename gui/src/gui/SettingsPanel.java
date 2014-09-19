package gui;

import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Insets;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BorderFactory;
import javax.swing.JComboBox;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.Border;

import util.Default;
import xml.Calendar;
import xml.Dates;
import xml.TimestepUnit;

import com.toedter.calendar.JDateChooser;

public class SettingsPanel extends JPanel {

	private static final long serialVersionUID = -8928464335165056558L;
	
	private static final int MARGIN_TOP = 0;
	private static final int MARGIN_BOTTOM = 10;
	private static final int MARGIN_LEFT = 10;
	private static final int MARGIN_RIGHT = 10;
	
	private static final String TITLE = "Basic settings";
	private static final String CALENDAR = "Calendar:";
	private static final String START_DATE = "Start date:";
	private static final String END_DATE = "End date:";
	private static final String TIMESTEP_UNIT = "Timestep unit:";
	
	private JLabel startDateLabel;
	private JDateChooser startDateChooser;
	
	private JLabel endDateLabel;
	private JDateChooser endDateChooser;
	
	private JLabel calendarLabel;
	private JComboBox<Calendar> calendarComboBox;
	
	private JLabel timestepUnitLabel;
	private JComboBox<TimestepUnit> timestepUnitComboBox;

	public SettingsPanel() {
		createLayout();
//		setVisible(false);
	}
	
	private void createLayout() {
		setLayout(new GridBagLayout());
		Border margin = BorderFactory.createEmptyBorder(MARGIN_TOP, MARGIN_LEFT, MARGIN_BOTTOM, MARGIN_RIGHT);
		Border title = BorderFactory.createTitledBorder(TITLE);
		setBorder(BorderFactory.createCompoundBorder(margin, title));
		
		startDateLabel = new JLabel(START_DATE);
		startDateChooser = new JDateChooser();
		startDateChooser.setDateFormatString(Default.DATE_FORMAT);
		startDateChooser.setFormattedDateString(Default.START_DATE);
		
		
		endDateLabel = new JLabel(END_DATE);
		endDateChooser = new JDateChooser();
		endDateChooser.setDateFormatString(Default.DATE_FORMAT);
		endDateChooser.setFormattedDateString(Default.END_DATE);
		
		calendarLabel = new JLabel(CALENDAR);
		calendarComboBox = new JComboBox<Calendar>(Calendar.values());
		calendarComboBox.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				boolean showCalendarButtons = calendarComboBox.getSelectedIndex() == 0; 
				startDateChooser.setCalendarButtonVisible(showCalendarButtons);
				endDateChooser.setCalendarButtonVisible(showCalendarButtons);
			}
		});		
		
		timestepUnitLabel = new JLabel(TIMESTEP_UNIT);
		timestepUnitComboBox = new JComboBox<TimestepUnit>(TimestepUnit.values());		
		
		GridBagConstraints c = new GridBagConstraints();
		c.insets = new Insets(5,5,0,5);  //top, left and right
		// add items to layout
		c.gridx = 0;
		c.gridy = 0;
		c.weightx = 0.0;
		c.anchor = GridBagConstraints.EAST;
		add(calendarLabel, c);
		
		c.gridx = 1;
		c.gridy = 0;
		c.weightx = 1.0;
		c.anchor = GridBagConstraints.WEST;
		add(calendarComboBox, c);
		
		c.gridx = 0;
		c.gridy = 1;
		c.weightx = 0.0;
		c.anchor = GridBagConstraints.EAST;
		add(startDateLabel, c);
		
		c.gridx = 1;
		c.gridy = 1;
		c.weightx = 0.5;
		c.anchor = GridBagConstraints.WEST;
		add(startDateChooser, c);
		
		c.gridx = 0;
		c.gridy = 2;
		c.weightx = 0.0;
		c.anchor = GridBagConstraints.EAST;
		add(endDateLabel, c);
		
		c.gridx = 1;
		c.gridy = 2;
		c.weightx = 0.5;
		c.anchor = GridBagConstraints.WEST;
		add(endDateChooser, c);
		
		c.gridx = 3;
		c.gridy = 0;
		c.weightx = 0.0;
		c.anchor = GridBagConstraints.EAST;
		add(timestepUnitLabel, c);
		
		c.gridx = 4;
		c.gridy = 0;
		c.weightx = 1.0;
		c.anchor = GridBagConstraints.WEST;
		add(timestepUnitComboBox, c);
		
		setSize(getPreferredSize());
	}
	
	//TODO: do we need this method at all? To think it over
	
	@Override
	public void setVisible(boolean visible) {
//		startDateLabel.setVisible(visible);
//		startDatePanel.setVisible(visible);
//		endDateLabel.setVisible(visible);
//		endDatePanel.setVisible(visible);
//		calendarLabel.setVisible(visible);
//		calendarComboBox.setVisible(visible);
//		timestepUnitLabel.setVisible(visible);
//		timestepUnitComboBox.setVisible(visible);
	}

	public void setSettingsValue(Dates dates, TimestepUnit timestepUnit) {
		calendarComboBox.setSelectedItem(dates.getCalendar());
		startDateChooser.setFormattedDateString(dates.getStartDate());
		endDateChooser.setFormattedDateString(dates.getEndDate());
		
		timestepUnitComboBox.setSelectedItem(timestepUnit);
	}
	
	public Dates getDates() {
		return new Dates(startDateChooser.getFormattedDateString(), endDateChooser.
				getFormattedDateString(), (Calendar) calendarComboBox.getSelectedItem());
	}
	
	public TimestepUnit getTimestepUnit() {
		return (TimestepUnit) timestepUnitComboBox.getSelectedItem();
	}
}
