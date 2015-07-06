package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.Component;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;

import javax.swing.BoxLayout;
import javax.swing.JButton;
import javax.swing.JComboBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.xml.CouplingOperation;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;
import de.mpg.mpimet.yacgui.xml.TransientCouple;

public class TimestepTab extends AbstractTab {

	private static final String USE_AS_DEFAULT_LABEL = "Use these parameters as default";
	private static final String FORGET_DEFAULT_LABEL = "Forget default parameters";
	
	private static final long serialVersionUID = 1287116936937629062L;
	
	private static final int DEFAULT_COLUMN_NUM = 7;

	private final static String TIMESTEP_UNIT_LABEL = "model timestep unit(s)";

	private Timestep timestep;
	private String timestepUnitString;
	
	private JFormattedTextField sourceTimestepInputField;
	private JFormattedTextField targetTimestepInputField;
	private JFormattedTextField couplingPeriodInputField;
	
	private JComboBox<String> operationList;

	private JFormattedTextField sourceTimeLagInputField;
	private JFormattedTextField targetTimeLagInputField;

	public TimestepTab(OnSaveButtonClickListener onSaveButtonClickListener, 
			WindowSizeListener listener, String dialogDescription, TransientCouple transientCouple,
			TimestepUnit timestepUnit) {
		super(onSaveButtonClickListener, listener, dialogDescription, transientCouple);
		this.timestep = transientCouple.getTimestep();
		this.timestepUnitString = timestepUnit.toString() + "(s)";
		createLayout();
	}
	
	//TODO: first three parameters should be with actual units,

	public void collectData() {
		// save source timestep
		int sourceValue = ((Number) sourceTimestepInputField.getValue()).intValue();
		timestep.setSource(sourceValue);
		
		// save target timestep
		int targetValue = ((Number) targetTimestepInputField.getValue()).intValue();
		timestep.setTarget(targetValue);
		
		// save coupling period
		int couplingPeriodtValue = ((Number) couplingPeriodInputField.getValue()).intValue();
		timestep.setCouplingPeriod(couplingPeriodtValue);
		
		// save coupling operation
		timestep.setCouplingOperation((String) operationList.getSelectedItem());
		
		// save lags
		int sourceTimeLagValue = ((Number) sourceTimeLagInputField.getValue()).intValue();
		timestep.setSourceTimeLag(sourceTimeLagValue);
		int targetTimeLagValue = ((Number) targetTimeLagInputField.getValue()).intValue();
		timestep.setTargetTimeLag(targetTimeLagValue);
	}
	
	@Override
	protected JPanel createCenterPanel() {
		// the panel and its layout
		JPanel optionsPanel = new JPanel();
		optionsPanel.setLayout(new BoxLayout(optionsPanel, BoxLayout.PAGE_AXIS));

		// source timestep
		JPanel sourceTimestepPanel = new JPanel();
		sourceTimestepPanel.add(new JLabel("Source timestep: "));
		sourceTimestepInputField = new JFormattedTextField();
		sourceTimestepInputField.setColumns(DEFAULT_COLUMN_NUM);
		sourceTimestepInputField.setValue(new Integer(timestep.getSource()));
		sourceTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimestepPanel.add(sourceTimestepInputField);
		sourceTimestepPanel.add(new JLabel(timestepUnitString));

		// target timestep
		JPanel targetTimestepPanel = new JPanel();
		targetTimestepPanel.add(new JLabel("Target timestep: "));
		targetTimestepInputField = new JFormattedTextField();
		targetTimestepInputField.setColumns(DEFAULT_COLUMN_NUM);
		targetTimestepInputField.setValue(new Integer(timestep.getTarget()));
		targetTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimestepPanel.add(targetTimestepInputField);
		targetTimestepPanel.add(new JLabel(timestepUnitString));

		// coupling period
		JPanel couplingPeriodPanel = new JPanel();
		couplingPeriodPanel.add(new JLabel("Coupling period: "));
		couplingPeriodInputField = new JFormattedTextField();
		couplingPeriodInputField.setColumns(DEFAULT_COLUMN_NUM);
		couplingPeriodInputField.setValue(new Integer(timestep.getCouplingPeriod()));
		couplingPeriodInputField.setHorizontalAlignment(JTextField.RIGHT);
		couplingPeriodPanel.add(couplingPeriodInputField);
		couplingPeriodPanel.add(new JLabel(timestepUnitString));

		// operation
		JPanel operationPanel = new JPanel();
		operationPanel.add(new JLabel("Operation: "));
		operationList = new JComboBox<String>(CouplingOperation.toStringArray());
		operationList.setSelectedItem(timestep.getCouplingOperation().toString());
		operationList.setBorder(new EmptyBorder(5, 5, 5, 5));
		operationPanel.add(operationList);

		// source lag
		JPanel sourceTimeLagPanel = new JPanel();
		sourceTimeLagPanel.add(new JLabel("Source Time Lag: "));
		sourceTimeLagInputField = new JFormattedTextField();
		sourceTimeLagInputField.setColumns(DEFAULT_COLUMN_NUM);
		sourceTimeLagInputField.setValue(new Integer(timestep.getSourceTimeLag()));
		sourceTimeLagInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimeLagPanel.add(sourceTimeLagInputField);
		sourceTimeLagPanel.add(new JLabel(TIMESTEP_UNIT_LABEL));

		// target lag
		JPanel targetTimeLagPanel = new JPanel();
		targetTimeLagPanel.add(new JLabel("Target Time Lag: "));
		targetTimeLagInputField = new JFormattedTextField();
		targetTimeLagInputField.setColumns(DEFAULT_COLUMN_NUM);
		targetTimeLagInputField.setValue(new Integer(timestep.getTargetTimeLag()));
		targetTimeLagInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimeLagPanel.add(targetTimeLagInputField);
		targetTimeLagPanel.add(new JLabel(TIMESTEP_UNIT_LABEL));
		
		//default button
		final JButton defaultTimestepBut = new JButton();
		defaultTimestepBut.setAlignmentX(Component.RIGHT_ALIGNMENT);
		if (!Timestep.hasUserDefaultTimestep()) {
			defaultTimestepBut.setText(USE_AS_DEFAULT_LABEL);
		} else {
			defaultTimestepBut.setText(FORGET_DEFAULT_LABEL);
		}
		
		defaultTimestepBut.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				
				if (!Timestep.hasUserDefaultTimestep()) {
					int source = ((Number) sourceTimestepInputField.getValue()).intValue();
					int target = ((Number) targetTimestepInputField.getValue()).intValue();
					int couplingPeriod = ((Number) couplingPeriodInputField.getValue()).intValue();
					String couplingOperation = (String) operationList.getSelectedItem();
					int sourceTimeLag = ((Number) sourceTimeLagInputField.getValue()).intValue();
					int targetTimeLag = ((Number) targetTimeLagInputField.getValue()).intValue();
					
					Timestep.setUserDefaultTimestep(new Timestep(source, target, couplingPeriod, couplingOperation, sourceTimeLag, targetTimeLag));
					defaultTimestepBut.setText(FORGET_DEFAULT_LABEL); 
				} else {
					Timestep.setUserDefaultTimestep(null);
					defaultTimestepBut.setText(USE_AS_DEFAULT_LABEL);
				}
			}
		});

		optionsPanel.add(sourceTimestepPanel);
		optionsPanel.add(targetTimestepPanel);
		optionsPanel.add(couplingPeriodPanel);
		optionsPanel.add(operationPanel);
		optionsPanel.add(sourceTimeLagPanel);
		optionsPanel.add(targetTimeLagPanel);
		optionsPanel.add(defaultTimestepBut);
		return optionsPanel;
	}
}
