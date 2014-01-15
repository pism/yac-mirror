package gui;

import java.awt.GridBagConstraints;
import java.awt.GridBagLayout;
import java.awt.Insets;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.text.SimpleDateFormat;

import javax.swing.BorderFactory;
import javax.swing.JComboBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.border.Border;

import util.Default;
import xml.Calendar;
import xml.TimestepUnit;

import com.toedter.calendar.JDateChooser;
import com.toedter.components.JSpinField;

public class SettingsPanel extends JPanel {

	private static final long serialVersionUID = -8928464335165056558L;
	
	private static final int HGAP = 10;
	private static final int MARGIN_TOP = 0;
	private static final int MARGIN_BOTTOM = 10;
	private static final int MARGIN_LEFT = 10;
	private static final int MARGIN_RIGHT = 10;
	private static final String TITLE = "Basic settings";
	private static final String CALENDAR = "Calendar";
	private static final String START_DATE = "Start date";
	private static final String END_DATE = "End date";
	private static final String TIMESTEP_UNIT = "Timestep unit";
	
	private JLabel startDateLabel;
	private DatePanel startDatePanel;
	private JLabel endDateLabel;
	private DatePanel endDatePanel;
	private JLabel calendarLabel;
	private JComboBox<Calendar> calendarComboBox;
	private JLabel timestepUnitLabel;
	private JComboBox<TimestepUnit> timestepUnitComboBox;

	public SettingsPanel() {
		createLayout();
		setVisible(false);
	}
	
	private void createLayout() {
		setLayout(new GridBagLayout());
		Border margin = BorderFactory.createEmptyBorder(MARGIN_TOP,
				MARGIN_LEFT, MARGIN_BOTTOM, MARGIN_RIGHT);
		Border title = BorderFactory.createTitledBorder(TITLE);
		setBorder(BorderFactory.createCompoundBorder(margin, title));
		GridBagConstraints c = new GridBagConstraints();
		
		// start date label
		startDateLabel = new JLabel(START_DATE);

		// start date
		startDatePanel = new DatePanel(Default.DATE_START);

		// end date label
		endDateLabel = new JLabel(END_DATE);

		// end date
		endDatePanel = new DatePanel(Default.DATE_END);
		
		// Calendar label
		calendarLabel = new JLabel(CALENDAR);
		
		// Calendar		
		calendarComboBox = new JComboBox<Calendar>(Calendar.toArray());
		calendarComboBox.addActionListener(new ActionListener() {			
			@Override
			public void actionPerformed(ActionEvent arg0) {
				startDatePanel.setCalendar(calendarComboBox.getSelectedIndex() == 0);
				endDatePanel.setCalendar(calendarComboBox.getSelectedIndex() == 0);
			}
		});		
		
		// timestep unit label
		timestepUnitLabel = new JLabel(TIMESTEP_UNIT);
		
		// timestep unit
		timestepUnitComboBox = new JComboBox<TimestepUnit>(
				TimestepUnit.toArray());		
		
		// add items to layout
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.anchor = GridBagConstraints.WEST;
		c.gridx = 0;
		c.gridy = 0;
		add(calendarLabel, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.gridx = 1;
		c.gridy = 0;
		add(calendarComboBox, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.anchor = GridBagConstraints.WEST;
		c.gridx = 0;
		c.gridy = 1;
		add(timestepUnitLabel, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.gridx = 1;
		c.gridy = 1;
		add(timestepUnitComboBox, c);
				
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.gridx = 2;
		c.gridy = 0;
		add(startDateLabel, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.fill = GridBagConstraints.HORIZONTAL;
		c.gridx = 3;
		c.gridy = 0;
		add(startDatePanel, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.gridx = 2;
		c.gridy = 1;
		add(endDateLabel, c);
		
		c.insets = new Insets(0,HGAP,0,HGAP);
		c.fill = GridBagConstraints.HORIZONTAL;
		c.gridx = 3;
		c.gridy = 1;
		add(endDatePanel, c);
	}
	
	@Override
	public void setVisible(boolean visible) {
		startDateLabel.setVisible(visible);
		startDatePanel.setVisible(visible);
		endDateLabel.setVisible(visible);
		endDatePanel.setVisible(visible);
		calendarLabel.setVisible(visible);
		calendarComboBox.setVisible(visible);
		timestepUnitLabel.setVisible(visible);
		timestepUnitComboBox.setVisible(visible);
	}

	private class DatePanel extends JPanel {
		
		private static final long serialVersionUID = -261911535101094788L;
		
		private String defaultText;
		
		private boolean calendar;
		
		private JFormattedTextField dateTextField;
		
		private JPanel calendarPanel;
		
		public DatePanel(String defaultText) {
			this.defaultText = defaultText;
			calendar = true;
			init();
		}
		
		private void init() {
			SimpleDateFormat format = new SimpleDateFormat("yyyy-MM-dd'T'HH:mm:ss.SSS");
			dateTextField = new JFormattedTextField(format);
			dateTextField.setColumns(20);
			dateTextField.setText(defaultText);
			add(dateTextField);
			dateTextField.setVisible(!calendar);
			
			calendarPanel = new JPanel();
			JDateChooser dayChooser = new JDateChooser();
			dayChooser.setDateFormatString("YYYY-MM-dd");
			JSpinField hours = new JSpinField(0, 23);
			hours.adjustWidthToMaximumValue();
			JSpinField minutes = new JSpinField(0, 59);
			minutes.adjustWidthToMaximumValue();
			JSpinField seconds = new JSpinField(0, 59);
			seconds.adjustWidthToMaximumValue();
			JSpinField milliseconds = new JSpinField(0, 999);
			milliseconds.adjustWidthToMaximumValue();
			calendarPanel.add(dayChooser);
			calendarPanel.add(hours);
			calendarPanel.add(new JLabel(":"));
			calendarPanel.add(minutes);
			calendarPanel.add(new JLabel(":"));
			calendarPanel.add(seconds);
			calendarPanel.add(new JLabel("."));
			calendarPanel.add(milliseconds);
			add(calendarPanel);
			calendarPanel.setVisible(calendar);
		}
		
		public void setCalendar(boolean calendar) {
			this.calendar = calendar;
			dateTextField.setVisible(!calendar);
			calendarPanel.setVisible(calendar);
		}
	}
}
